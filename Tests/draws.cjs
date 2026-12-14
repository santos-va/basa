// Count canvas draws in an actual play frame. --check-view also checks the tactical map camera.
const { chromium } = require('playwright');
const assert = require('node:assert/strict');
const fs = require('node:fs');

// Runs inside Chromium before Three.js creates its context. Inspect the GPU state at draw time
// so changing the CSS alone cannot make a pair of split views pass as one arena.
function observeFrame() {
    let nextFrame;
    let now = 0;
    let sample;
    window.requestAnimationFrame = callback => { nextFrame = callback; };
    const proto = WebGL2RenderingContext.prototype;
    const clear = proto.clear;
    proto.clear = function (mask) {
        if (sample?.checkView && (mask & this.COLOR_BUFFER_BIT) && !this.getParameter(this.DRAW_FRAMEBUFFER_BINDING)) {
            sample.clears++;
        }
        return clear.call(this, mask);
    };
    for (const name of ['drawArrays', 'drawElements', 'drawArraysInstanced', 'drawElementsInstanced']) {
        const draw = proto[name];
        proto[name] = function (...args) {
            if (sample && !this.getParameter(this.DRAW_FRAMEBUFFER_BINDING)) {
                sample.draws++;
                if (sample.checkView) {
                    const full = [0, 0, this.drawingBufferWidth, this.drawingBufferHeight];
                    const matches = box => box.every((v, i) => v === full[i]);
                    if (!matches(this.getParameter(this.VIEWPORT)) ||
                        (this.isEnabled(this.SCISSOR_TEST) && !matches(this.getParameter(this.SCISSOR_BOX)))) {
                        sample.partial = true;
                    }
                    if (!sample.view) {
                        const program = this.getParameter(this.CURRENT_PROGRAM);
                        const uniform = name => {
                            const location = this.getUniformLocation(program, name);
                            return location && this.getUniform(program, location);
                        };
                        const projection = uniform('projectionMatrix');
                        let view = uniform('viewMatrix');
                        // Some shaders only retain the combined model-view. Recover the camera
                        // from a draw that also uploads the object's world transform.
                        if (projection && !view) {
                            const model = uniform('modelMatrix'), modelView = uniform('modelViewMatrix');
                            if (model && modelView) view = new DOMMatrix(modelView)
                                .multiply(new DOMMatrix(model).inverse()).toFloat32Array();
                        }
                        if (view && projection) {
                            sample.view = Array.from(view);
                            sample.projection = Array.from(projection);
                        }
                    }
                }
            }
            return draw.apply(this, args);
        };
    }
    window.measureFrame = (checkView = false) => {
        sample = { draws: 0, clears: 0, partial: false, checkView };
        nextFrame(now += 34);
        const frame = sample;
        sample = null;
        return frame;
    };
}

// WebGL matrices are column-major. Test the outside wall corners, up to 5 m above the floor
// (a station jump plus the character), against the actual camera transforms sent to the GPU.
function checkArena(frame, bounds) {
    assert(frame.draws > 0, 'No game geometry was drawn');
    assert.equal(frame.clears, 1, 'Expected one color clear on the tactical map');
    assert(!frame.partial, 'An arena draw used a partial canvas viewport or scissor');
    assert(frame.view && frame.projection, 'Could not read the camera matrices from game geometry');
    const transform = (m, v) => [0, 1, 2, 3].map(row =>
        v.reduce((sum, value, col) => sum + value * m[col * 4 + row], 0));
    const project = (x, y, z) => {
        const clip = transform(frame.projection, transform(frame.view, [x, y, z, 1]));
        return clip.slice(0, 3).map(v => v / clip[3]);
    };
    for (const x of bounds.x) for (const y of [0, 5]) for (const z of bounds.z) {
        const projected = project(x, y, z);
        assert(projected.every(v => Math.abs(v) < 1), `Arena corner (${x}, ${y}, ${z}) clipped: ${projected}`);
    }
    const origin = project(0, 0, 0);
    assert(project(1, 0, 0)[0] > origin[0], 'Right movement must project right');
    assert(project(0, 0, -1)[1] > origin[1], 'Forward movement must project up');
    assert(project(0, 1, 0)[1] > origin[1] + 0.001, 'The pitch must show the height of objects');
}

(async () => {
    const args = process.argv.slice(2);
    const checkView = args.includes('--check-view');
    const files = args.filter(arg => arg !== '--check-view');
    if (!files.length) files.push('Basa.html');
    const browser = await chromium.launch({ executablePath: process.env.CHROMIUM || '/usr/bin/chromium',
        args: ['--enable-unsafe-swiftshader', '--use-angle=swiftshader'] });
    try {
        for (const file of files) {
            const page = await browser.newPage({ viewport: { width: 1280, height: 720 } });
            await page.evaluate(observeFrame);
            await page.setContent(fs.readFileSync(file, 'utf8'));
            await page.evaluate(() => window.measureFrame());
            const click = id => page.evaluate(id => document.getElementById(id).click(), id);
            if (!checkView) {
                await click('go');
                const frame = await page.evaluate(() => window.measureFrame());
                assert(frame.draws > 0, 'Missing gameplay frame');
                console.log(file, frame.draws);
            } else {
                // The four perimeter walls in the canonical layout enclose the playable area.
                const walls = require('../Design/layout.json').blocks.filter(b => b[5] === 0);
                const bounds = { x: [], z: [] };
                for (const [axis, i] of [['x', 0], ['z', 1]]) {
                    bounds[axis] = [Math.min(...walls.map(b => b[i] - b[i + 2] / 2)),
                        Math.max(...walls.map(b => b[i] + b[i + 2] / 2))];
                }
                // At DPR 1 these sizes are below the automatic resolution cap. Wait for the
                // real canvas resize, so the previous aspect ratio cannot pass by accident.
                const waitForCanvas = () => page.waitForFunction(() => {
                    const canvas = document.querySelector('#screen');
                    return canvas.width === innerWidth && canvas.height === canvas.clientHeight;
                }, null, { polling: 20, timeout: 3000 });
                for (const map of ['yard', 'orbit']) {
                    await click(map);
                    await click('go');
                    for (const [width, height] of [[1280, 720], [540, 800], [1720, 720]]) {
                        await page.setViewportSize({ width, height });
                        await waitForCanvas();
                        const play = await page.evaluate(() => window.measureFrame());
                        assert(play.draws > 0, 'Missing gameplay frame');
                        const label = `${map}-${width}x${height}`;
                        if (process.env.CAPTURE) await page.screenshot({ path: `${process.env.CAPTURE}/${label}.png` });
                        await page.keyboard.press('Tab');
                        assert(await page.locator('#map-bar').isVisible(), 'Expected tactical map');
                        await waitForCanvas();
                        const tactical = await page.evaluate(() => window.measureFrame(true));
                        checkArena(tactical, bounds);
                        if (process.env.CAPTURE) await page.screenshot({ path: `${process.env.CAPTURE}/${label}-map.png` });
                        console.log(`${file} ${label}: play ${play.draws} draws, map ${tactical.draws} draws, arena fits`);
                        await page.keyboard.press('Tab');
                    }
                    await page.keyboard.press('Escape');
                    await click('home');
                }
            }
            await page.close();
        }
    } finally { await browser.close(); }
})().catch(err => { console.error(err); process.exitCode = 1; });

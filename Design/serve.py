"""Loopback design surface. Only the two annotation lists can be changed."""
from http.server import BaseHTTPRequestHandler, HTTPServer
from pathlib import Path
import json
import math
import os
import secrets
import sys
import tempfile

ROOT = Path(__file__).resolve().parent
PORT = int(sys.argv[1]) if len(sys.argv)>1 else 3210
ORIGIN = f"http://127.0.0.1:{PORT}"
KEY = secrets.token_hex(18)
FILE = ROOT.parent/'Saved/Design/layout.json'
FILE.parent.mkdir(parents=True,exist_ok=True)
EMPTY = dict(revision=0,station=[],yard=[])

def read():
    return json.loads(FILE.read_text()) if FILE.exists() else EMPTY

def valid(item):
    if not isinstance(item,dict) or set(item)!={'kind','ink','label','pts'}:
        return False
    if item['kind'] not in ['line','arrow','pin','rect'] or item['ink'] not in ['lime','aqua','coral','lilac']:
        return False
    if not isinstance(item['label'],str) or len(item['label'])>120:
        return False
    pts=item['pts']
    return isinstance(pts,list) and 1<=len(pts)<=1200 and all(
        isinstance(p,list) and len(p)==2 and all(type(v) in (float,int) and math.isfinite(v) and abs(v)<=20 for v in p)
        for p in pts)

class Handler(BaseHTTPRequestHandler):
    def reply(self,status,data,mime='application/json'):
        self.send_response(status)
        self.send_header('Content-Type',mime+'; charset=utf-8')
        self.send_header('Cache-Control','no-store')
        self.send_header('X-Frame-Options','DENY')
        self.send_header('Content-Length',str(len(data)))
        self.end_headers()
        self.wfile.write(data)

    def do_GET(self):
        if self.headers.get('Host')!=ORIGIN[7:]:
            return self.send_error(403)
        if self.path=='/':
            html=(ROOT/'board.html').read_text().replace('__KEY__',KEY).replace('__PLAN__',(ROOT/'layout.json').read_text())
            self.reply(200,html.encode(),'text/html')
        elif self.path=='/marks':
            self.reply(200,json.dumps(read(),ensure_ascii=False).encode())
        else:
            self.reply(404,b'{}')

    def do_POST(self):
        if self.path!='/marks' or self.headers.get('Origin')!=ORIGIN or self.headers.get('X-Board')!=KEY:
            return self.send_error(403)
        try:
            n=int(self.headers.get('Content-Length',0))
            if not 0<n<=2_000_000:
                return self.send_error(413)
            d=json.loads(self.rfile.read(n))
            if set(d)!={'revision','station','yard'} or any(
                not isinstance(d[k],list) or len(d[k])>240 or not all(map(valid,d[k])) for k in ('station','yard')):
                return self.send_error(400)
            if d['revision']!=read()['revision']:
                return self.reply(409,b'{}')
            d['revision']+=1
            with tempfile.NamedTemporaryFile(dir=FILE.parent,delete=False,mode='w',encoding='utf-8') as f:
                json.dump(d,f,ensure_ascii=False,allow_nan=False)
            os.replace(f.name,FILE)
            self.reply(200,json.dumps({'revision':d['revision']}).encode())
        except (ValueError,TypeError,OverflowError,RecursionError):
            self.send_error(400)

    def log_message(self,*args):
        pass

if __name__=='__main__':
    print(ORIGIN,flush=True)
    HTTPServer(('127.0.0.1',PORT),Handler).serve_forever()

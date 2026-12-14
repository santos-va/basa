#pragma once

namespace basa {
struct DoorGeometry {
    static constexpr float CenterX=8, FrontZ=15.5f, BackZ=11.6f, LeftX=6, RightX=10, HalfOpening=.8f;
    static constexpr float HalfWall=.09f;
    // Visit the solid strips. Returning true stops the traversal (collision or sight hit).
    template<class Predicate>
    static bool hits(bool open, Predicate hit) {
        const float h=HalfWall;
        return hit(LeftX-h,LeftX+h,BackZ-h,FrontZ+h) ||
               hit(RightX-h,RightX+h,BackZ-h,FrontZ+h) ||
               hit(LeftX,RightX,BackZ-h,BackZ+h) ||
               hit(LeftX,open?CenterX-HalfOpening:RightX,FrontZ-h,FrontZ+h) ||
               (open && hit(CenterX+HalfOpening,RightX,FrontZ-h,FrontZ+h));
    }
};
}

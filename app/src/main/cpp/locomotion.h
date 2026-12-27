#pragma once

namespace Locomotion{
inline float swingMultiplier(float handY,float headY,bool gripping){
 return gripping||headY-handY>.65f?1.65f:.9f;
}
inline bool canClimb(float handY,float headY,bool gripping){
 return gripping&&handY>headY-1.05f;
}
inline bool swingActive(float speed){
 return speed>.08f;
}
}

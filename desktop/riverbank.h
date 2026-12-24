#pragma once
// River embankment in metres. Mesh and walking/occlusion queries share the same layout.
namespace bank {
constexpr float paving=1.45f, rim=8.86f, half=3.64f, step=.415f, riser=.145f, jetty=12.12f;
constexpr int steps=5;
constexpr float edge=54, rear=-17.22f;
constexpr float posts[]={8.21f,21.85f,35.49f,49.13f};
constexpr float seats[]={7.17f,16.46f,25.75f,35.04f,44.33f};
constexpr float lamps[]={5.05f,15.15f,25.25f,35.35f,45.45f};
constexpr float seatZ=-3.18f, postZ=7.04f, lanternZ=-11.76f;
inline float level(float z){
 return paving-riser*clamp(int(floorf((z-rim)/step))+1,0,steps);
}
}


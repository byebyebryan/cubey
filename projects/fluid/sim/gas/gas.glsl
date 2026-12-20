layout(push_constant) uniform Constants {
    uvec4 grid;
    uvec4 stepInfo; // tick, view, subpass, scene
    vec4 options;
    vec4 camera;
    vec4 outputSize;
} pc;

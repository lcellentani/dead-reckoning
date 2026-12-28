// Every surface in the game: a flat colour, a 1 m grid and one point light, carried by the camera's ship.
//
// SDL decides the register spaces: vertex uniforms go in space1 and pixel uniforms in space3.

cbuffer VertexUniforms : register(b0, space1) {
    // Named result_from_source, so a product reads right to left. Matrices are column-major, as in GLM.
    float4x4 clip_from_world;
    float4x4 world_from_model;
};

cbuffer PixelUniforms : register(b0, space3) {
    float3 light_position;  // world space
};

// Matches SurfaceVertex in surface_mesh.h. SDL numbers the attributes TEXCOORD0, 1, 2...
struct VertexInput {
    float3 position : TEXCOORD0;
    float3 normal : TEXCOORD1;
    float3 color : TEXCOORD2;
    float2 grid : TEXCOORD3;
};

struct PixelInput {
    float4 clip_position : SV_Position;
    float3 world_position : TEXCOORD0;
    float3 normal : TEXCOORD1;
    float3 color : TEXCOORD2;
    float2 grid : TEXCOORD3;
};

PixelInput vertex_main(VertexInput input) {
    const float4 world_position = mul(world_from_model, float4(input.position, 1.0));

    PixelInput output;
    output.clip_position = mul(clip_from_world, world_position);
    output.world_position = world_position.xyz;
    // Models are only moved and turned, never scaled, so normals can use the same matrix.
    output.normal = mul((float3x3)world_from_model, input.normal);
    output.color = input.color;
    output.grid = input.grid;
    return output;
}

// How much of this pixel a grid line covers, 0..1.
float grid_coverage(float2 grid) {
    const float line_width = 0.04;  // metres
    const float2 pixel_size = fwidth(grid);
    const float2 distance_to_line = abs(frac(grid - 0.5) - 0.5);
    // Never draw a line thinner than a pixel; draw it fainter instead. Otherwise distant lines flicker as you move,
    // which is easily mistaken for jitter in the motion itself.
    const float2 drawn_width = max(line_width, pixel_size);
    const float2 coverage = saturate((0.5 * drawn_width - distance_to_line) / pixel_size + 0.5);
    const float2 faded = coverage * line_width / drawn_width;
    return max(faded.x, faded.y);
}

float4 pixel_main(PixelInput input) : SV_Target0 {
    const float3 to_light = light_position - input.world_position;
    const float distance_to_light = length(to_light);
    const float facing = saturate(dot(normalize(input.normal), to_light / distance_to_light));
    const float falloff = 1.0 / (1.0 + distance_to_light * distance_to_light / 900.0);

    const float ambient = 0.2;
    const float3 surface = lerp(input.color, input.color * 0.25, grid_coverage(input.grid));
    const float3 lit = surface * (ambient + 0.8 * facing * falloff);

    // Lighting is computed in linear light, but the screen expects gamma-encoded values.
    return float4(pow(saturate(lit), 1.0 / 2.2), 1.0);
}

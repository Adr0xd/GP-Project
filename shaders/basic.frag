#version 410 core

// Blinn-Phong lighting in eye space with two lights:
//   1. a global directional light (sun / moon)
//   2. a flashlight (spotlight) attached to the camera

in vec3 fPosEye;
in vec3 fNormalEye;
in vec2 fTexCoords;

in vec4 fPosLightSpace;
uniform sampler2DShadow shadowMap;

out vec4 fColor;

uniform sampler2D diffuseTexture;

// directional light
uniform vec3 lightDir;       // eye space, pointing TOWARD the light
uniform vec3 lightColor;

// flashlight
uniform bool flashlightOn;
uniform vec3 flashColor;

const float ambientStrength  = 0.2;
const float specularStrength = 0.5;
const float shininess        = 64.0;

// flashlight cone, as cosines of the angles from the beam axis
const float innerCut = 0.9763;   // cos(12.5 deg): full brightness inside
const float outerCut = 0.9537;   // cos(17.5 deg): dark outside, smooth fade between

// flashlight attenuation: 1 / (1 + kl*d + kq*d^2)
const float attLinear    = 0.045;
const float attQuadratic = 0.0075;

uniform samplerCube skybox;
uniform float reflectivity;
uniform float emissive;     // > 0: the texture's alpha is a light (lit windows) that shows at night
uniform mat4 view;
uniform bool flatShading;
uniform samplerCube skyboxNight;
uniform float nightFactor;

// street lamps: point lights, on only at night
const int MAX_LAMPS = 32;
uniform int  lampCount;
uniform vec3 lampPosEye[MAX_LAMPS];   // eye space
uniform vec3 lampColor;               // already scaled by nightFactor on the CPU: black by day

// lamp attenuation 1 / (1 + kl*d + kq*d^2): a pool of light about 20 m wide
const float lampLinear    = 0.22;
const float lampQuadratic = 0.20;
const float lampRange     = 20.0;     // farther than this a lamp adds almost nothing: skip it

uniform float fogDensity;
uniform vec3 fogColor;

// diffuse + specular contribution of one light
// L = direction from the fragment toward the light (normalized)
vec3 blinnPhong(vec3 L, vec3 N, vec3 V, vec3 color, vec3 texColor)
{
    vec3 H = normalize(L + V);                       // half vector (Blinn)
    float diff = max(dot(N, L), 0.0);
    float spec = pow(max(dot(N, H), 0.0), shininess);
    return diff * color * texColor + specularStrength * spec * color;
}

float computeShadow(vec3 N, vec3 L)
{
    vec3 coords = fPosLightSpace.xyz / fPosLightSpace.w;
    coords = coords * 0.5 + 0.5;
    if (coords.z > 1.0) return 0.0;

    float bias = max(0.0015 * (1.0 - dot(N, L)), 0.00015);

    vec2 texel = 1.0 / vec2(textureSize(shadowMap, 0));
    float lit = 0.0;
    for (int x = -1; x <= 1; x++) {
        for (int y = -1; y <= 1; y++) {
            lit += texture(shadowMap, vec3(coords.xy + vec2(x, y) * texel, coords.z - bias));
        }
    }
    return 1.0 - lit / 9.0;
}

void main()
{
    vec3 N = normalize(fNormalEye);    // re-normalize: interpolation shortens it
    if(flatShading){
        N = normalize(cross(dFdx(fPosEye), dFdy(fPosEye)));
    }
     vec3 V = normalize(-fPosEye);      // toward the camera (origin in eye space)
    vec4 texel = texture(diffuseTexture, fTexCoords);
    vec3 texColor = texel.rgb;

    // 1. directional light - the only ambient term
    vec3 color = ambientStrength * lightColor * texColor;
    float shadow = computeShadow(N, normalize(lightDir));
    color += (1.0 - shadow) * blinnPhong(normalize(lightDir), N, V, lightColor, texColor);

    // 2. flashlight: at the eye-space origin, pointing down -Z
    if (flashlightOn) {
        vec3 L = normalize(-fPosEye);                    // fragment -> flashlight
        float theta = dot(-L, vec3(0.0, 0.0, -1.0));     // cos(angle to the beam axis)
        float cone  = clamp((theta - outerCut) / (innerCut - outerCut), 0.0, 1.0);

        float d   = length(fPosEye);
        float att = 1.0 / (1.0 + attLinear * d + attQuadratic * d * d);

        color += cone * att * blinnPhong(L, N, V, flashColor, texColor);
    }

    // 3. street lamps
    if (lampColor != vec3(0.0)) {
        for (int i = 0; i < lampCount; i++) {
            vec3 toLamp = lampPosEye[i] - fPosEye;
            float d = length(toLamp);
            if (d > lampRange) continue;
            float att = 1.0 / (1.0 + lampLinear * d + lampQuadratic * d * d);
            color += att * blinnPhong(toLamp / d, N, V, lampColor, texColor);
        }
    }

    vec3 I = normalize(fPosEye);                    // camera → fragment (incident ray)
    vec3 R = reflect(I, N);                         // bounced ray, eye space
    vec3 Rworld = transpose(mat3(view)) * R;        // eye → world: undo the camera's rotation
    vec3 envColor = mix(texture(skybox, Rworld).rgb, texture(skyboxNight, Rworld).rgb, nightFactor);
    color = mix(color, envColor, reflectivity);

    // lit windows: warm light from inside, only at night
    color += emissive * nightFactor * texel.a * vec3(1.0, 0.78, 0.45);

    float dist = length(fPosEye);
    float fogFactor = exp(-pow(fogDensity * dist, 2.0));   // 1 = clear, 0 = only fog
    color = mix(fogColor, color, clamp(fogFactor, 0.0, 1.0));

    fColor = vec4(min(color, 1.0), 1.0);
}

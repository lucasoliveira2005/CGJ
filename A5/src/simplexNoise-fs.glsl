#version 460 core

in vec3 exPosition;
in vec3 exNormal;

out vec4 FragmentColor;

uniform float shininess;
uniform vec3 viewPos;

struct DirLight {
    vec3 direction;
    vec3 ambient;
    vec3 diffuse;
    vec3 specular;
};

struct PointLight {
    vec3 position;
    float constant;
    float linear;
    float quadratic;
    vec3 ambient;
    vec3 diffuse;
    vec3 specular;
};

uniform DirLight dirLight;
uniform PointLight pointLight;

// --- Parâmetros da rodela de madeira ---
const float OBJECT_RADIUS = 200.0;

const vec3  LIGHT_WOOD    = vec3(0.84, 0.71, 0.50); // Creme/pinho claro
const vec3  PITH_COLOR    = vec3(0.28, 0.15, 0.07); // Centro escuro (medula)
const vec3  BARK_LIGHT    = vec3(0.32, 0.19, 0.10); // Casca clara
const vec3  BARK_DARK     = vec3(0.11, 0.06, 0.03); // Fendas da casca

const float RING_FREQ     = 11.0;  // Número de anéis
const float NOISE_AMOUNT  = 0.12;  // Ondulação suave dos anéis
const float NOISE_SCALE   = 1.5;   // Escala da deformação orgânica
const float BUMP_STRENGTH = 0.03;  // Relevo suave

// =========================================================================
// Simplex 3D (Shadertoy - Nikita Miropolskiy, licença MIT)
// =========================================================================
uvec3 pcg3d(uvec3 v) {
    v = v * 1664525u + 1013904223u;
    v.x += v.y * v.z; v.y += v.z * v.x; v.z += v.x * v.y;
    v ^= v >> 16u;
    v.x += v.y * v.z; v.y += v.z * v.x; v.z += v.x * v.y;
    return v;
}

vec3 random3(vec3 c) {
    uvec3 v = pcg3d(uvec3(ivec3(c)));
    return vec3(v >> 8u) * (1.0 / 16777216.0) - 0.5;
}

const float F3 = 0.3333333;
const float G3 = 0.1666667;

float simplex3d(vec3 p) {
    vec3 s = floor(p + dot(p, vec3(F3)));
    vec3 x = p - s + dot(s, vec3(G3));

    vec3 e = step(vec3(0.0), x - x.yzx);
    e.z *= 1.0 - e.x * e.y;
    vec3 i1 = e * (1.0 - e.zxy);
    vec3 i2 = 1.0 - e.zxy * (1.0 - e);

    vec3 x1 = x - i1 + G3;
    vec3 x2 = x - i2 + 2.0 * G3;
    vec3 x3 = x - 1.0 + 3.0 * G3;

    vec4 w, d;
    w.x = dot(x, x);
    w.y = dot(x1, x1);
    w.z = dot(x2, x2);
    w.w = dot(x3, x3);

    w = max(0.5 - w, 0.0);

    d.x = dot(random3(s), x);
    d.y = dot(random3(s + i1), x1);
    d.z = dot(random3(s + i2), x2);
    d.w = dot(random3(s + 1.0), x3);

    w *= w;
    w *= w;
    d *= w;

    return dot(d, vec4(128.0));
}

const mat3 rot1 = mat3(-0.37, 0.36, 0.85, -0.14, -0.93, 0.34, 0.92, 0.01, 0.4);
const mat3 rot2 = mat3(-0.55, -0.39, 0.74, 0.33, -0.91, -0.24, 0.77, 0.12, 0.63);
const mat3 rot3 = mat3(-0.71, 0.52, -0.47, -0.08, -0.72, -0.68, -0.7, -0.45, 0.56);

float simplex3d_fractal(vec3 m) {
    return 0.5333333 * simplex3d(m * rot1)
         + 0.2666667 * simplex3d(2.0 * m * rot2)
         + 0.1333333 * simplex3d(4.0 * m * rot3)
         + 0.0666667 * simplex3d(8.0 * m);
}

// =========================================================================
// Iluminação Blinn-Phong
// =========================================================================
vec3 CalcDirLight(DirLight light, vec3 normal, vec3 viewDir, vec3 matAmbient, vec3 matDiffuse, vec3 matSpecular) {
    vec3 lightDir = normalize(-light.direction);
    vec3 halfwayDir = normalize(lightDir + viewDir);

    float diff = max(dot(normal, lightDir), 0.0);
    float spec = pow(max(dot(normal, halfwayDir), 0.0), shininess);

    vec3 ambient  = light.ambient  * matAmbient;
    vec3 diffuse  = light.diffuse  * diff * matDiffuse;
    vec3 specular = light.specular * spec * matSpecular;
    return (ambient + diffuse + specular);
}

vec3 CalcPointLight(PointLight light, vec3 normal, vec3 fragPos, vec3 viewDir, vec3 matAmbient, vec3 matDiffuse, vec3 matSpecular) {
    vec3 lightDir = normalize(light.position - fragPos);
    vec3 halfwayDir = normalize(lightDir + viewDir);

    float diff = max(dot(normal, lightDir), 0.0);
    float spec = pow(max(dot(normal, halfwayDir), 0.0), shininess);

    float distance    = length(light.position - fragPos);
    float attenuation = 1.0 / (light.constant + light.linear * distance + light.quadratic * (distance * distance));

    vec3 ambient  = light.ambient  * matAmbient * attenuation;
    vec3 diffuse  = light.diffuse  * diff * matDiffuse * attenuation;
    vec3 specular = light.specular * spec * matSpecular * attenuation;
    return (ambient + diffuse + specular);
}

// =========================================================================
// Main
// =========================================================================
void main(void) {
    // Normaliza as coordenadas pelo raio do teu disco
    vec3 pos = exPosition / OBJECT_RADIUS;
    vec3 N = normalize(exNormal);

    // Máscara que separa o topo/base (1.0) da lateral do disco / casca (0.0)
    float isTop = smoothstep(0.4, 0.7, abs(N.y));

    // --- 1. Topo da rodela (anéis concêntricos com A + B + cor variável) ---
    vec3 noisePos = pos * NOISE_SCALE;
    float warp = simplex3d_fractal(vec3(noisePos.x, noisePos.y * 0.2, noisePos.z));

    float dist = length(pos.xz);
    float radialDist = pow(dist, 1.35);

    float ringValue = (radialDist + warp * NOISE_AMOUNT) * RING_FREQ;
    float ringID = floor(ringValue);
    float ringFract = fract(ringValue);

    float ringRand      = simplex3d(vec3(ringID * 1.73, 0.5, 0.2)) * 0.5 + 0.5;
    float ringColorRand = simplex3d(vec3(ringID * 3.17, 2.1, 0.8)) * 0.5 + 0.5;
    float ringWidth     = mix(0.26, 0.60, ringRand);

    float edgeSoftness = 0.04;
    float ringMask = smoothstep(0.0, edgeSoftness, ringFract)
                   * (1.0 - smoothstep(ringWidth - 0.12, ringWidth + edgeSoftness, ringFract));

    vec3 ringDark = vec3(0.36, 0.18, 0.07);
    vec3 ringWarm = vec3(0.68, 0.42, 0.20);
    vec3 currentRingColor = mix(ringDark, ringWarm, ringColorRand);

    float alongRing = simplex3d(pos * vec3(2.8, 0.5, 2.8)) * 0.5 + 0.5;
    currentRingColor = mix(currentRingColor, LIGHT_WOOD, alongRing * 0.30);

    vec3 lightVarColor = mix(LIGHT_WOOD, vec3(0.76, 0.60, 0.40), alongRing * 0.5 + ringColorRand * 0.3);

    float ringStrength = mix(0.45, 1.0, ringRand * 0.6 + (1.0 - ringColorRand) * 0.4);
    vec3 topColor = mix(lightVarColor, currentRingColor, ringMask * ringStrength);

    float grainMid  = simplex3d(pos * vec3(45.0, 8.0, 45.0));
    float grainFine = simplex3d(pos * vec3(160.0, 20.0, 160.0));
    float fineGrain = grainMid * 0.65 + grainFine * 0.35;
    topColor *= 0.88 + 0.24 * (fineGrain * 0.5 + 0.5);

    float heartwood = 1.0 - smoothstep(0.0, 0.45, dist);
    topColor = mix(topColor, topColor * vec3(0.88, 0.80, 0.72), heartwood * 0.5);

    float pith = 1.0 - smoothstep(0.015, 0.04, dist + warp * 0.015);
    topColor = mix(topColor, PITH_COLOR, pith);

    // --- 2. Lateral da rodela + borda fina mais escura no topo ---
    float barkNoise = simplex3d_fractal(pos * vec3(8.0, 2.5, 8.0)) * 0.5 + 0.5;
    vec3 barkColor = mix(BARK_DARK, BARK_LIGHT, barkNoise);

    // Empurrado para fora e muito mais fino (ajusta 1.16 e 1.22 conforme o raio real do teu disco)
    float edgeNoise = simplex3d_fractal(pos * vec3(12.0, 2.0, 12.0)) * 0.02;
    float edgeBarkMask = smoothstep(1.16, 1.22, dist + edgeNoise);

    // Escurecimento quente e subtil mesmo junto à borda
    float edgeShade = smoothstep(1.06, 1.20, dist + edgeNoise);
    topColor = mix(topColor, topColor * vec3(0.65, 0.50, 0.38), edgeShade * 0.55);

    float barkAmount = clamp((1.0 - isTop) + edgeBarkMask, 0.0, 1.0);
    vec3 woodColor = mix(topColor, barkColor, barkAmount);

    // --- 3. Relevo subtil via dFdx/dFdy ---
    float height = mix(ringMask * 0.4 + fineGrain * 0.1, barkNoise * 2.0, barkAmount);
    vec3 dPosX = dFdx(pos);
    vec3 dPosY = dFdy(pos);
    float dH_X = dFdx(height);
    float dH_Y = dFdy(height);

    vec3 r1 = cross(dPosY, N);
    vec3 r2 = cross(N, dPosX);
    float det = dot(dPosX, r1);
    vec3 surfGrad = sign(det) * (dH_X * r1 + dH_Y * r2);
    vec3 bumpedNormal = normalize(N - BUMP_STRENGTH * surfGrad);

    // --- 4. Iluminação Blinn-Phong da cena ---
    vec3 viewDir = normalize(viewPos - exPosition);

    vec3 matAmbient  = woodColor;
    vec3 matDiffuse  = woodColor;
    vec3 matSpecular = mix(vec3(0.08), vec3(0.02), barkAmount);

    vec3 color = CalcDirLight(dirLight, bumpedNormal, viewDir, matAmbient, matDiffuse, matSpecular);
    color += CalcPointLight(pointLight, bumpedNormal, exPosition, viewDir, matAmbient, matDiffuse, matSpecular);

    FragmentColor = vec4(color, 1.0);
}
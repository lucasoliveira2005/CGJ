#version 460 core

in vec3 exPosition;
in vec3 exNormal;

out vec4 FragmentColor;

uniform vec3 baseColor;
uniform float shininess;
uniform vec3 viewPos;
uniform samplerCube skyBox;

uniform float refractiveIndex;
uniform float f0;
uniform float alpha;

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

vec3 CalcDirLight(DirLight light, vec3 normal, vec3 viewDir, vec3 matAmbient, vec3 matDiffuse, vec3 matSpecular, out vec3 outSpecular) {
    vec3 lightDir = normalize(-light.direction);
    vec3 halfwayDir = normalize(lightDir + viewDir);

    float diff = max(dot(normal, lightDir), 0.0);
    float spec = pow(max(dot(normal, halfwayDir), 0.0), shininess);

    vec3 ambient  = light.ambient  * matAmbient;
    vec3 diffuse  = light.diffuse  * diff * matDiffuse;
    outSpecular   = light.specular * spec * matSpecular;
    return (ambient + diffuse);
}

vec3 CalcPointLight(PointLight light, vec3 normal, vec3 fragPos, vec3 viewDir, vec3 matAmbient, vec3 matDiffuse, vec3 matSpecular, out vec3 outSpecular) {
    vec3 lightDir = normalize(light.position - fragPos);
    vec3 halfwayDir = normalize(lightDir + viewDir);

    float diff = max(dot(normal, lightDir), 0.0);
    float spec = pow(max(dot(normal, halfwayDir), 0.0), shininess);

    float distance    = length(light.position - fragPos);
    float attenuation = 1.0 / (light.constant + light.linear * distance + light.quadratic * (distance * distance));

    vec3 ambient  = light.ambient  * matAmbient * attenuation;
    vec3 diffuse  = light.diffuse  * diff * matDiffuse * attenuation;
    outSpecular   = light.specular * spec * matSpecular * attenuation;
    return (ambient + diffuse);
}

void main(void)
{
    vec3 normal = normalize(exNormal);
    vec3 incidentDir = normalize(exPosition - viewPos);     // camera -> fragmento
    vec3 viewDir = -incidentDir;                            // fragmento -> camera

    // Environment Mapping (reflection and refraction)
    vec3 reflectDir = reflect(incidentDir, normal);
    vec3 refractDir = refract(incidentDir, normal, 1.0 / refractiveIndex);

    vec3 reflectionColor = texture(skyBox, reflectDir).rgb;
    vec3 refractionColor = texture(skyBox, refractDir).rgb;

    vec3 tintedRefraction = mix(baseColor, refractionColor * baseColor, 0.50);

    // 2. Fórmula de Fresnel (Schlick)
    float cosTheta = max(dot(normal, viewDir), 0.0);
    float fresnel = pow(1.0 - max(dot(normal, viewDir), 0.0), 3.0); // mais concentrado nas bordas
    fresnel = clamp(f0 + fresnel * 1.2, 0.0, 1.0);
    vec3 envColor  = mix(tintedRefraction, reflectionColor, clamp(fresnel, 0.0, 0.85));

    // Blinn-Phong
    vec3 matAmbient  = baseColor * 0.25;
    vec3 matDiffuse  = baseColor * 0.45;
    vec3 matSpecular = vec3(1.0);

    vec3 dirSpec, pointSpec;
    vec3 lightColor = CalcDirLight(dirLight, normal, viewDir, matAmbient, matDiffuse, matSpecular, dirSpec);
    lightColor += CalcPointLight(pointLight, normal, exPosition, viewDir, matAmbient, matDiffuse, matSpecular, pointSpec);
    vec3 specularColor = dirSpec + pointSpec;

    // Final color
    vec3 finalColor = envColor + lightColor * 0.5 + specularColor * 2.5;

    float finalAlpha = clamp(alpha + fresnel * 0.9 + length(specularColor) * 1.5, 0.0, 1.0);
    FragmentColor = vec4(finalColor, finalAlpha);
}
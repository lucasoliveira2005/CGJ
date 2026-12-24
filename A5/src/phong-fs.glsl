#version 460 core

in vec3 exPosition;
in vec3 exNormal;

out vec4 FragmentColor;

uniform vec3 baseColor;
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

void main(void) {
    vec3 norm = normalize(exNormal);
    vec3 viewDir = normalize(viewPos - exPosition);

    // Material mate (espuma e base de madeira)
    vec3 matAmbient  = baseColor;
    vec3 matDiffuse  = baseColor;
    vec3 matSpecular = vec3(0.2);

    vec3 color = CalcDirLight(dirLight, norm, viewDir, matAmbient, matDiffuse, matSpecular);
    color += CalcPointLight(pointLight, norm, exPosition, viewDir, matAmbient, matDiffuse, matSpecular);

    FragmentColor = vec4(color, 1.0);
}
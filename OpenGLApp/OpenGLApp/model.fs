#version 330 core
out vec4 FragColor;

in vec3 FragPos;
in vec3 Normal;
in vec2 TexCoords;

// Convenzione di naming usata da Mesh::Draw() [Slide 9.2 - pagine 18-19]
struct Material {
    sampler2D texture_diffuse1;
};

struct Light {
    vec3 position;
    vec3 ambient;
    vec3 diffuse;
    float constant;
    float linear;
    float quadratic;
};

uniform Material material;
uniform Light light;
uniform bool hasDiffuseTexture;
uniform vec3 materialColor; // Colore solido Kd letto dal file .mtl
uniform vec3 tintColor;     // vec3(1.0) normale, piu' luminoso se il giocatore e' vicino

void main()
{
    // Se il modello ha una texture la campiona, altrimenti usa il colore esadecimale del .mtl
    vec4 baseSample = hasDiffuseTexture
        ? texture(material.texture_diffuse1, TexCoords)
        : vec4(materialColor, 1.0);

    // Illuminazione diffusa + ambientale coerente con la luce di Calcifer
    vec3 norm = normalize(Normal);
    vec3 lightDir = normalize(light.position - FragPos);
    float diff = max(dot(norm, lightDir), 0.0);

    float distance = length(light.position - FragPos);
    float attenuation = 1.0 / (light.constant + light.linear * distance + light.quadratic * (distance * distance));

    vec3 ambient = (light.ambient + vec3(0.35)) * baseSample.rgb;
    vec3 diffuse = light.diffuse * diff * baseSample.rgb * attenuation;

    vec3 result = (ambient + diffuse) * tintColor;
    FragColor = vec4(result, baseSample.a);
}
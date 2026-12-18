#version 330 core
out vec4 FragColor;

in vec3 FragPos; // Posizione del frammento in world space [Slide 9.1 - pagina 22]
in vec3 Normal;  // Normale interpolata dal vertex shader [Slide 9.1 - pagina 20]

// Proprieta' del materiale: componenti ambient, diffuse e specular, più shininess [Slide 9.1 - pagine 37-38]
struct Material {
    vec3 ambient;    // colore che la superficie riflette sotto luce ambientale
    vec3 diffuse;    // colore della superficie sotto luce diffusa
    vec3 specular;   // colore del riflesso (highlight)
    float shininess; // Controlla la dimensione e la concentrazione del riflesso speculare [Slide 9.1 - pagina 32]
};

// Proprietà della luce e coefficienti di attenuazione (estensione: LearnOpenGL "Light casters", linkata a pagina 50 - Slide 9.1)
struct Light {
    vec3 position;
    vec3 ambient;
    vec3 diffuse;
    vec3 specular;
    float constant;
    float linear;
    float quadratic;
};
// Materiale e luce ricevuti dal programma principale tramite uniform [Slide 9.1 - pagina 37 e 45]
uniform Material material; 
uniform Light light;       

void main()
{
    // Componente ambient: illuminazione di base indipendente dalla direzione della luce [Slide 9.1 - pagine 13-14, 41, 47]
    vec3 ambient = light.ambient * material.ambient;

    // Componente diffuse: dipende dall'angolo tra la normale e la direzione verso la luce
    vec3 norm = normalize(Normal);                              // normale a lunghezza unitaria [Slide 9.1 - pagina 23]
    vec3 lightDir = normalize(light.position - FragPos);        // direzione frammento -> luce [Slide 9.1 - pagina 23]
    float diff = max(dot(norm, lightDir), 0.0);                 // dot product = coseno dell'angolo; max evita valori negativi [Slide 9.1 - pagina 24]
    vec3 diffuse = light.diffuse * (diff * material.diffuse);   // [Slide 9.1 - pagine 41, 47]

    // Componente specular: simula il riflesso della luce in base alla direzione di vista [Slide 9.1 - pagine 27-28]
    // La camera e' ortografica zenitale: la direzione frammento -> camera è costante e pari a (0,0,1)
    vec3 viewDir = vec3(0.0, 0.0, 1.0);
    vec3 reflectDir = reflect(-lightDir, norm);                 // lightDir negato perche' reflect() vuole il vettore luce -> frammento [Slide 9.1 - pagina 31]
    float spec = pow(max(dot(viewDir, reflectDir), 0.0), material.shininess); // [Slide 9.1 - pagine 32, 41]
    vec3 specular = light.specular * (spec * material.specular);

    // Attenuazione: riduce l'intensità della luce in funzione della distanza [LearnOpenGL, "Light casters"]
    float distance = length(light.position - FragPos);
    float attenuation = 1.0 / (light.constant + light.linear * distance + light.quadratic * distance * distance);

    // Somma delle componenti ambient, diffuse e specular; l'attenuazione si applica solo alle ultime due [Slide 9.1 - pagina 41]
    vec3 result = ambient + (diffuse + specular) * attenuation;
    FragColor = vec4(result, 1.0);
}

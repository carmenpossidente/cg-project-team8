#version 330 core
layout (location = 0) in vec3 aPos;
// Attributo 1 = coordinate texture: non usato da questo shader (il VAO del quad le contiene, ma qui vengono ignorate)
layout (location = 2) in vec3 aNormal; // Normale del vertice, letta dall'attributo 2 [Slide 9.1 - pagina 18]

out vec3 FragPos; // Posizione del frammento in world space, inviata al fragment shader [Slide 9.1 - pagina 22]
out vec3 Normal;  // Normale inviata al fragment shader, dove avvengono i calcoli di illuminazione [Slide 9.1 - pagina 20]

uniform mat4 model;      // Come "transform" nello shader attuale: porta il quad dal local space al world space
uniform mat4 view;
uniform mat4 projection;

void main()
{
    // Posizione in world space: si moltiplica SOLO per la model matrix (non per view e projection),
    // perche' tutti i calcoli di illuminazione sono fatti in world space [Slide 9.1 - pagina 22]
    FragPos = vec3(model * vec4(aPos, 1.0));

    // Normal matrix: corregge la normale quando la model matrix contiene scale non uniformi o rotazioni.
    // Le slide 9.1 usano direttamente "Normal = aNormal" (pagina 20), che e' corretto solo se l'oggetto non e' scalato/ruotato;
    // qui e' stata aggiunta (riferimento: LearnOpenGL "Basic Lighting") cosi' lo shader resta valido anche per modelli ruotati (es. Assimp)
    Normal = mat3(transpose(inverse(model))) * aNormal;

    gl_Position = projection * view * vec4(FragPos, 1.0); // equivale a projection * view * model * aPos [Slide 9.1 - pagina 5]
}

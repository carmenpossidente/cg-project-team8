#version 330 core
out vec4 FragColor;

in vec2 TexCoord;

uniform vec4 ourColor; uniform sampler2D ourTexture; // Campionatore di texture [Slide 05] 
uniform bool useTexture; // Flag per scegliere se usare la texture o il colore solido

void main()
{
    if (useTexture) { 
        // Campiona il colore dell'immagine [Slide 05 - p. 45] 
        FragColor = texture(ourTexture, TexCoord); 
    } else { 
        FragColor = ourColor; 
    }
}
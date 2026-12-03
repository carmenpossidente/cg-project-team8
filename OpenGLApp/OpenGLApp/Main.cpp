#include <glad/glad.h> // GLAD deve essere incluso prima di GLFW [Slide 04.2 - pagina 5]
#include <GLFW/glfw3.h>
#include "stb_image.h"

// [Slide 06 - pagina 5]
#include <glm/glm.hpp> 
#include <glm/gtc/matrix_transform.hpp> 
#include <glm/gtc/type_ptr.hpp>

#include "shader_s.h" // Classe Shader: legge shader.vs/.fs, compila, linka e fornisce use() e i setter delle uniform [Example_17, Slide 05 - Encapsulating Shaders]
#include <iostream>
#include <vector>
#include <cmath> // [Example_06]

void framebuffer_size_callback(GLFWwindow* window, int width, int height);
void processInput(GLFWwindow* window);
void mouse_callback(GLFWwindow* window, double xposIn, double yposIn); // Traccia il cursore per l'hover [Slide 06] 
// Funzioni di interazione per prossimità (World Space) 
void handleSpaceAction(); 
bool tryPickupProximity(); 
bool tryFeedProximity(); 

// Dimensioni finestra in coordinate schermo
const unsigned int SCR_WIDTH = 800;
const unsigned int SCR_HEIGHT = 600;

// Semi-ampiezze del frustum ortografico in world space per la camera zenitale fissa [Slide 06 - pagina 24]
const float WORLD_HALF_W = 5.0f;
const float WORLD_HALF_H = 4.0f;

// Variabili deltaTime e lastFrame per rendere la velocità indipendente dal frame rate [Example_17]
float deltaTime = 0.0f;
float lastFrame = 0.0f;
bool spacePressedLastFrame = false;

// Dimensioni correnti della finestra: aggiornate in framebuffer_size_callback e usate per convertire il cursore in coordinate mondo
int windowWidth = static_cast<int>(SCR_WIDTH);
int windowHeight = static_cast<int>(SCR_HEIGHT);

// Posizione del cursore in coordinate schermo, aggiornata da mouse_callback (stessa idea di xpos/ypos in mouse_callback)
// [Appunti Modulo 06 §4 "Mouse Look Around"; Example/Slide: da completare]
float mouseX = SCR_WIDTH / 2.0f;
float mouseY = SCR_HEIGHT / 2.0f;
// Stato del tasto sinistro al frame precedente: stesso schema di spacePressedLastFrame per reagire a un solo click
bool mousePressedLastFrame = false;
// Indice dell'oggetto sotto il cursore (-1 = nessuno)
int hoveredItemIndex = -1;

struct RoomBlock {
    glm::vec2 center;
    glm::vec2 size;
    glm::vec4 color;
};

struct Collectible {
    glm::vec2 pos;
    float baseScale;
    float phase;
    glm::vec4 color;
    bool collected;
    bool fedToCalcifer;
};

// Fluttuazione verticale dell'oggetto [Example_06, Slide 05 - pagina 22]
inline float itemFloatOffset(const Collectible& item, float time)
{
    return 0.08f * sin(time * 3.2f + item.phase);
}

// Creazione mondo di gioco - Muri perimetrali, mobili e ostacoli (per adesso non implementati)
std::vector<RoomBlock> roomBlocks = {
    // Muri perimetrali
    { glm::vec2(0.0f,  3.55f), glm::vec2(6.6f, 0.25f), glm::vec4(0.32f, 0.31f, 0.30f, 1.0f) },
    { glm::vec2(0.0f, -3.55f), glm::vec2(6.6f, 0.25f), glm::vec4(0.32f, 0.31f, 0.30f, 1.0f) },
    { glm::vec2(-3.18f,  0.0f), glm::vec2(0.25f, 7.35f), glm::vec4(0.32f, 0.31f, 0.30f, 1.0f) },
    { glm::vec2(3.18f,  0.0f), glm::vec2(0.25f, 7.35f), glm::vec4(0.32f, 0.31f, 0.30f, 1.0f) },

    // Rettangoli e quadrati per identificare tavoli, sedie e mobili vari
    { glm::vec2(-0.40f,  3.05f), glm::vec2(3.60f, 0.65f), glm::vec4(0.46f, 0.44f, 0.42f, 1.0f) },
    { glm::vec2(-1.10f,  2.42f), glm::vec2(1.75f, 0.55f), glm::vec4(0.42f, 0.40f, 0.38f, 1.0f) },
    { glm::vec2(-1.55f,  0.95f), glm::vec2(0.85f, 1.45f), glm::vec4(0.44f, 0.42f, 0.40f, 1.0f) },
    { glm::vec2(-0.15f,  0.75f), glm::vec2(0.42f, 0.42f), glm::vec4(0.50f, 0.47f, 0.44f, 1.0f) }, // sedia_1 vicino al tavolo centrale
    { glm::vec2(1.05f, -0.10f), glm::vec2(1.05f, 2.65f), glm::vec4(0.47f, 0.45f, 0.43f, 1.0f) }, // tavolo grande
    { glm::vec2(1.85f, -0.15f), glm::vec2(0.42f, 0.42f), glm::vec4(0.50f, 0.47f, 0.44f, 1.0f) }, // sedia_2 vicino al tavolo centrale
    { glm::vec2(-2.65f,  0.35f), glm::vec2(0.55f, 0.85f), glm::vec4(0.43f, 0.41f, 0.39f, 1.0f) }, // armadietto sinistra
    { glm::vec2(-2.70f, -0.95f), glm::vec2(0.55f, 1.15f), glm::vec4(0.43f, 0.41f, 0.39f, 1.0f) }, // scaffale sinistra
    { glm::vec2(-2.82f, -2.15f), glm::vec2(0.42f, 0.85f), glm::vec4(0.43f, 0.41f, 0.39f, 1.0f) }, // mobile sinistra
    { glm::vec2(-2.65f, -3.05f), glm::vec2(0.65f, 0.38f), glm::vec4(0.43f, 0.41f, 0.39f, 1.0f) },
    { glm::vec2(-1.60f, -3.10f), glm::vec2(0.42f, 0.42f), glm::vec4(0.50f, 0.47f, 0.44f, 1.0f) },
    { glm::vec2(2.25f, -2.25f), glm::vec2(1.15f, 0.85f), glm::vec4(0.44f, 0.42f, 0.40f, 1.0f) },
    { glm::vec2(2.55f, -3.10f), glm::vec2(0.55f, 0.65f), glm::vec4(0.43f, 0.41f, 0.39f, 1.0f) },
    { glm::vec2(1.75f, -3.20f), glm::vec2(0.75f, 0.48f), glm::vec4(0.43f, 0.41f, 0.39f, 1.0f) },
    { glm::vec2(0.85f, -3.25f), glm::vec2(0.75f, 0.35f), glm::vec4(0.43f, 0.41f, 0.39f, 1.0f) }
};

// Posizione e dimensione del giocatore
glm::vec2 playerPos(0.0f, -2.1f);
const float playerSpeed = 2.6f;
const float playerSize = 0.32f;

// Posizione e dimensione del caminetto/sfera in alto a sinistra e di Calcifer
glm::vec2 hearthPos(-2.35f, 1.85f);
const float hearthSize = 0.95f;
const float calciferBaseSize = 0.7f;

// Minimal logic: un solo oggetto trasportato alla volta dal giocatore e conteggio oggetti depositati a Calcifer
int carriedItemIndex = -1;
int fedCount = 0;

// 6 oggetti raccoglibili distribuiti (posizione fissa) [Volendo si possono randomizzare]
std::vector<Collectible> items = {
    { glm::vec2(1.05f,  0.55f), 0.24f, 0.0f, glm::vec4(0.95f, 0.55f, 0.12f, 1.0f), false, false }, // 1° nel grande rettangolo centrale
    { glm::vec2(1.05f, -0.75f), 0.24f, 1.1f, glm::vec4(0.95f, 0.55f, 0.12f, 1.0f), false, false }, // 2° nel grande rettangolo centrale
    { glm::vec2(2.80f,  3.15f), 0.24f, 2.2f, glm::vec4(1.00f, 0.72f, 0.20f, 1.0f), false, false }, // angolo a destra della stanza
    { glm::vec2(-2.80f, -3.15f), 0.24f, 3.3f, glm::vec4(1.00f, 0.72f, 0.20f, 1.0f), false, false }, // angolo a sinistra della stanza
    { glm::vec2(-2.82f, -2.15f), 0.24f, 4.4f, glm::vec4(1.00f, 0.72f, 0.20f, 1.0f), false, false }, // 3° rettangolo sul lato sinistro
    { glm::vec2(1.85f,  0.45f), 0.24f, 5.5f, glm::vec4(1.00f, 0.72f, 0.20f, 1.0f), false, false }  // cerchio vicino al rettangolo centrale
};

// Gli shader non sono più stringhe dentro il main.cpp: 
// sono nei file esterni shader.vs (vertex) e shader.fs (fragment), letti dalla classe Shader [Example_17, Slide 05 - Encapsulating Shaders]

int main()
{
    glfwInit();
    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);

#ifdef __APPLE__
    glfwWindowHint(GLFW_OPENGL_FORWARD_COMPAT, GL_TRUE);
#endif

    // glfw window creation e associazione dell'OpenGL context alla finestra [Example_00, Slide 04.2 - pagina 10]
    GLFWwindow* window = glfwCreateWindow(SCR_WIDTH, SCR_HEIGHT, "Calcifer Room", NULL, NULL);
    if (window == NULL)
    {
        std::cout << "Failed to create GLFW window" << std::endl;
        glfwTerminate();
        return -1;
    }
    glfwMakeContextCurrent(window);
    // Registra la callback per aggiornare il viewport quando cambia la dimensione della finestra [Example_00, Slide 04.2 - pagina 17-18]
    glfwSetFramebufferSizeCallback(window, framebuffer_size_callback);
    // Registra la callback del cursore con lo stesso schema di framebuffer_size_callback [Appunti Modulo 06 §4 "Mouse Look Around"; Example/Slide: da completare]
    // NON si usa glfwSetInputMode(..., GLFW_CURSOR_DISABLED) degli appunti: serve il cursore visibile per cliccare sugli oggetti
    glfwSetCursorPosCallback(window, mouse_callback);

    // glad: carica i puntatori a funzione OpenGL a runtime prima di chiamare funzioni gl* [Example_00, Slide 04.2 - pagina 14]
    if (!gladLoadGLLoader((GLADloadproc)glfwGetProcAddress))
    {
        std::cout << "Failed to initialize GLAD" << std::endl;
        return -1;
    }

    // Crea lo shader program da file esterni: il costruttore legge i sorgenti con ifstream/stringstream, compila vertex e fragment shader, li linka,
    // controlla gli errori ed elimina gli shader object. Sostituisce tutto il codice manuale di [Example_03, Slide 04.2 - pagina 54-62]
    // I percorsi sono relativi alla working directory dell'eseguibile [Example_17, Slide 05 - Encapsulating Shaders]
    Shader ourShader("shader.vs", "shader.fs");

    // Quad unitario: Posizione (3 float) + Coord. Texture (2 float) [Slide 05 - p. 42] 
    float vertices[] = { 
    // Posizioni (x, y, z)      // Coord. Texture (s, t) 
    0.5f, 0.5f, 0.0f,           1.0f, 1.0f, // In alto a destra 
    0.5f, -0.5f, 0.0f,          1.0f, 0.0f, // In basso a destra 
    -0.5f, -0.5f, 0.0f,         0.0f, 0.0f, // In basso a sinistra 
    -0.5f, 0.5f, 0.0f,          0.0f, 1.0f // In alto a sinistra 
    };
    
    unsigned int indices[] = { // note that we start from 0! [Example_04]
        0, 1, 3, // first Triangle
        1, 2, 3  // second Triangle
    };
    unsigned int VBO, VAO, EBO;
    glGenVertexArrays(1, &VAO); // Crea un Vertex Array Object per salvare configurazione attributi ed EBO [Example_04, Slide 04.2 - pagina 71-73]
    glGenBuffers(1, &VBO); // Crea un Vertex Buffer Object per memorizzare i dati dei vertici nella memoria GPU [Example_04, Slide 04.2 - pagina 44-45]
    glGenBuffers(1, &EBO); // Crea un Element Buffer Object per memorizzare gli indici di disegno [Example_04, Slide 04.2 - pagina 81]

    // bind the Vertex Array Object first, then bind and set vertex buffer(s), and then configure vertex attributes(s) [Example_04]
    glBindVertexArray(VAO);

    glBindBuffer(GL_ARRAY_BUFFER, VBO);
    glBufferData(GL_ARRAY_BUFFER, sizeof(vertices), vertices, GL_STATIC_DRAW); // Copia i vertici sul target GL_ARRAY_BUFFER per uso statico [Example_04, Slide 04.2 - pagina 46-48]

    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, EBO);
    glBufferData(GL_ELEMENT_ARRAY_BUFFER, sizeof(indices), indices, GL_STATIC_DRAW); // Copia gli indici nel target GL_ELEMENT_ARRAY_BUFFER salvato nel VAO [Example_04, Slide 04.2 - pagina 83, 86]

    // Attributo 0: Posizione (3 float, stride 5\*float, offset 0) [Slide 04.2 / 05] 
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 5 * sizeof(float), (void*)0); 
    glEnableVertexAttribArray(0); 
    
    // Attributo 1: Coordinate di Texture (2 float, stride 5\*float, offset 3\*float) [Slide 05 - p. 43] 
    glVertexAttribPointer(1, 2, GL_FLOAT, GL_FALSE, 5 * sizeof(float), (void*)(3 * sizeof(float))); 
    glEnableVertexAttribArray(1);

    // Proiezione ortografica con frustum box per la vista dall'alto e view identità (camera zenitale fissa) [Slide 06 - pagina 24]
    glm::mat4 projection = glm::ortho(-WORLD_HALF_W, WORLD_HALF_W, -WORLD_HALF_H, WORLD_HALF_H, -1.0f, 1.0f);
    glm::mat4 view = glm::mat4(1.0f);

    // Lo shader va attivato PRIMA di aggiornare le uniform [Slide 05 - Uniforms]
    // projection e view vengono inviate una sola volta fuori dal loop perché non cambiano mai (camera fissa).
    // In Example_17 la projection è inviata allo stesso modo, mentre la view è nel loop perché lì la camera si muove [Example_17, Slide 06 - Coordinate Systems]
    ourShader.use();
    ourShader.setMat4("projection", projection);
    ourShader.setMat4("view", view);

    // Inverte l'asse Y per allineamento coordinate OpenGL [Slide 05 - p. 55]
    stbi_set_flip_vertically_on_load(true);

    // Generazione e binding della texture GPU [Slide 05 - p. 37-38]
    unsigned int calciferTexture;
    glGenTextures(1, &calciferTexture);
    glBindTexture(GL_TEXTURE_2D, calciferTexture);

    // Parametri Wrapping e Filtering [Slide 05 - p. 26, 29, 41]
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);

    // Caricamento immagine da disco e trasferimento a VRAM [Slide 05 - p. 36, 39, 41]
    int width, height, nrChannels;
    unsigned char* data = stbi_load("calcifer.png", &width, &height, &nrChannels, 0);
    if (data)
    {
        GLenum format = (nrChannels == 4) ? GL_RGBA : GL_RGB;
        glTexImage2D(GL_TEXTURE_2D, 0, format, width, height, 0, format, GL_UNSIGNED_BYTE, data); // [Slide 05 - p. 39]
        glGenerateMipmap(GL_TEXTURE_2D); // [Slide 05 - p. 41]
        stbi_image_free(data); // [Slide 05 - p. 41]
    }
    else {
        std::cout << "Failed to load texture" << std::endl;
    }

    // Abilita il Blending e gestisce la trasparenza (canale Alpha delle PNG) [Slide 04.2 - p. 15]
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

    // render loop: disegna continuamente i frame finché non viene richiesta la chiusura della finestra [Example_00, Example_02, Slide 04.2 - pagina 19]
    while (!glfwWindowShouldClose(window))
    {
        // Aggiorna deltaTime tra frame corrente e precedente per movimenti uniformi su qualsiasi hardware [Example_17, Slide 06 - pagina 57-58]
        float currentFrame = static_cast<float>(glfwGetTime());
        deltaTime = currentFrame - lastFrame;
        lastFrame = currentFrame;

        // input [Example_02]
        processInput(window);

        // render: pulisce il color buffer con il colore impostato per evitare residui del frame precedente [Example_02, Slide 04.2 - pagina 30-31]
        glClearColor(0.12f, 0.12f, 0.13f, 1.0f);
        glClear(GL_COLOR_BUFFER_BIT);

        // Riattiva lo shader program e associa il VAO prima delle draw call; 
        // view e projection sono già state inviate prima del loop [Example_17, Example_04, Slide 04.2 - pagina 76]
        ourShader.use();
        glBindVertexArray(VAO);

        // Gli oggetti standard non usano la texture di Calcifer
        ourShader.setBool("useTexture", false);

        // Pavimento della stanza: parte sempre dalla matrice identità prima di applicare la scala [Example_11, Slide 06 - pagina 7]
        glm::mat4 model = glm::mat4(1.0f);
        model = glm::scale(model, glm::vec3(6.4f, 7.2f, 1.0f));
        // Invia le uniform tramite i setter della classe Shader (al posto di glGetUniformLocation + glUniformMatrix4fv/glUniform4fv):
        // "transform" è la model matrix che porta il quad dal local space al world space, "ourColor" è la uniform vec4 letta dal fragment shader.
        // Nel vertex shader: clip = projection * view * transform * vec4(aPos, 1.0) [Example_17 (setMat4 "model"), Slide 05 - Uniforms, Slide 06 - Coordinate Systems]
        ourShader.setMat4("transform", model);
        ourShader.setVec4("ourColor", glm::vec4(0.24f, 0.23f, 0.22f, 1.0f));
        glDrawElements(GL_TRIANGLES, 6, GL_UNSIGNED_INT, 0); // Disegna i 6 indici (2 triangoli) salvati nell'EBO del VAO [Example_04, Slide 04.2 - pagina 84]

        // Blocchi statici della piantina: trasla al centro del blocco e scala alle sue dimensioni [Example_11, Slide 06 - pagina 10-11]
        for (const auto& block : roomBlocks)
        {
            model = glm::mat4(1.0f);
            model = glm::translate(model, glm::vec3(block.center.x, block.center.y, 0.0f));
            model = glm::scale(model, glm::vec3(block.size.x, block.size.y, 1.0f));
            ourShader.setMat4("transform", model);
            ourShader.setVec4("ourColor", block.color);
            glDrawElements(GL_TRIANGLES, 6, GL_UNSIGNED_INT, 0);
        }

        // Placeholder del caminetto/sfera in alto a sinistra
        model = glm::mat4(1.0f);
        model = glm::translate(model, glm::vec3(hearthPos.x, hearthPos.y, 0.0f));
        model = glm::scale(model, glm::vec3(hearthSize, hearthSize, 1.0f));
        ourShader.setMat4("transform", model);
        ourShader.setVec4("ourColor", glm::vec4(0.38f, 0.35f, 0.33f, 1.0f));
        glDrawElements(GL_TRIANGLES, 6, GL_UNSIGNED_INT, 0);

        // Calcifer animato con texture: attiva la texture unit 0, associa calciferTexture e abilita useTexture [Example_06, Example_11, Slide 05 - pagina 22, 46, 49]
        glActiveTexture(GL_TEXTURE0);                   // Attiva Texture Unit 0 [Slide 05 - p. 46]
        glBindTexture(GL_TEXTURE_2D, calciferTexture);  // Bind texture Calcifer [Slide 05 - p. 49]
        ourShader.setBool("useTexture", true);          // Abilita campionamento nello shader

        float feedBoost = 1.0f + 0.08f * fedCount;
        float pulse = 1.0f + 0.14f * sin(currentFrame * 5.0f);
        model = glm::mat4(1.0f);
        model = glm::translate(model, glm::vec3(hearthPos.x, hearthPos.y, 0.0f));
        model = glm::scale(model, glm::vec3(calciferBaseSize * pulse * feedBoost, calciferBaseSize * pulse * feedBoost, 1.0f));
        ourShader.setMat4("transform", model);
        ourShader.setVec4("ourColor", glm::vec4(1.0f, 0.42f, 0.08f, 1.0f));
        glDrawElements(GL_TRIANGLES, 6, GL_UNSIGNED_INT, 0);

        // Ripristina useTexture a false per i successivi oggetti a tinta unita
        ourShader.setBool("useTexture", false);

        // Oggetti raccoglibili: applica traslazione (con fluttuazione), rotazione su Z nel tempo e scala [Example_11, Example_12, Slide 06 - pagina 14]
        for (size_t i = 0; i < items.size(); i++)
        {
            if (items[i].fedToCalcifer)
                continue;

            glm::vec2 drawPos = items[i].pos;
            float floatOffset = itemFloatOffset(items[i], currentFrame);
            float scaleMult = 1.0f;
            glm::vec4 itemColor = items[i].color;

            if (static_cast<int>(i) == carriedItemIndex)
            {
                drawPos = playerPos + glm::vec2(0.0f, 0.35f);
                scaleMult = 0.8f;
            }
            else if (static_cast<int>(i) == hoveredItemIndex)
            {
                // Evidenzia l'oggetto sotto il cursore con una scala maggiore e un colore piu' chiaro (feedback del mouse) [Slide 06 - pagina 10-11]
                scaleMult = 1.35f;
                itemColor = glm::vec4(1.0f, 0.95f, 0.6f, 1.0f);
            }

            model = glm::mat4(1.0f);
            model = glm::translate(model, glm::vec3(drawPos.x, drawPos.y + floatOffset, 0.0f));
            model = glm::rotate(model, currentFrame * 2.0f + items[i].phase, glm::vec3(0.0f, 0.0f, 1.0f));
            model = glm::scale(model, glm::vec3(items[i].baseScale * scaleMult, items[i].baseScale * scaleMult, 1.0f));
            ourShader.setMat4("transform", model);
            ourShader.setVec4("ourColor", itemColor);
            glDrawElements(GL_TRIANGLES, 6, GL_UNSIGNED_INT, 0);
        }

        // Giocatore nello spazio
        model = glm::mat4(1.0f);
        model = glm::translate(model, glm::vec3(playerPos.x, playerPos.y, 0.0f));
        model = glm::scale(model, glm::vec3(playerSize, playerSize, 1.0f));
        ourShader.setMat4("transform", model);
        ourShader.setVec4("ourColor", glm::vec4(0.25f, 0.70f, 0.95f, 1.0f));
        glDrawElements(GL_TRIANGLES, 6, GL_UNSIGNED_INT, 0);

        // glfw: swap buffers per evitare flickering (double buffer) e poll events per elaborare gli eventi di input [Example_00, Slide 04.2 - pagina 21-22]
        glfwSwapBuffers(window);
        glfwPollEvents();
    }

    // optional: de-allocate all resources once they've outlived their purpose [Example_04, Slide 04.2 - pagina 23]
    glDeleteVertexArrays(1, &VAO);
    glDeleteBuffers(1, &VBO);
    glDeleteBuffers(1, &EBO);
    // Elimina lo shader program tramite l'ID della classe Shader; 
    // Example_17 non lo fa (lascia pulire al sistema), ma è una buona pratica [Example_04, Slide 04.2 - pagina 23]
    glDeleteProgram(ourShader.ID);

    // glfw: terminate, clearing all previously allocated GLFW resources [Example_00, Slide 04.2 - pagina 23]
    glfwTerminate();
    return 0;
}

// Raccoglie l'oggetto se il giocatore si trova sufficientemente vicino
bool tryPickupProximity() {
    if (carriedItemIndex != -1) return false; // Ha già un oggetto in mano

    for (size_t i = 0; i < items.size(); i++) {
        if (!items[i].collected && !items[i].fedToCalcifer) {
            // Calcola la distanza tra il giocatore e l'oggetto
            float dist = glm::length(playerPos - items[i].pos);
            if (dist < 0.6f) { // Se è a portata del personaggio
                carriedItemIndex = static_cast<int>(i);
                items[i].collected = true;
                std::cout << "Raccolto oggetto #" << i << std::endl;
                return true;
            }
        }
    }
    return false;
}

// Nutre Calcifer se il giocatore è vicino al caminetto
bool tryFeedProximity() {
    if (carriedItemIndex == -1) return false; // Non ha oggetti da consegnare

    // Calcola la distanza tra il giocatore e Calcifer
    float distCalcifer = glm::length(playerPos - hearthPos);
    if (distCalcifer < 0.8f) { // Se è vicino al caminetto
        items[carriedItemIndex].fedToCalcifer = true;
        carriedItemIndex = -1;
        fedCount++;
        std::cout << "Calcifer nutrito! (" << fedCount << "/" << items.size() << ")" << std::endl;
        return true;
    }
    return false;
}

// Esegue l'azione quando si preme SPAZIO
void handleSpaceAction() {
    if (carriedItemIndex != -1) {
        tryFeedProximity();    // Se trasporta un oggetto -> nutre Calcifer
    }
    else {
        tryPickupProximity();  // Se ha le mani libere -> raccoglie un oggetto vicino
    }
}

// Callback del cursore (salva solo la posizione)
// [Appunti Modulo 06 §4 "Mouse Look Around" - mouse_callback con xposIn/yposIn e static_cast<float>; Example/Slide: da completare]
void mouse_callback(GLFWwindow* window, double xposIn, double yposIn)
{
    mouseX = static_cast<float>(xposIn);
    mouseY = static_cast<float>(yposIn);
}

// process all input: query GLFW whether relevant keys are pressed/released this frame and react accordingly [Example_01]
void processInput(GLFWwindow* window)
{
    if (glfwGetKey(window, GLFW_KEY_ESCAPE) == GLFW_PRESS)
        glfwSetWindowShouldClose(window, true);

    // Movimento WASD del giocatore
    glm::vec2 moveDir(0.0f);
    if (glfwGetKey(window, GLFW_KEY_W) == GLFW_PRESS) moveDir.y += 1.0f;
    if (glfwGetKey(window, GLFW_KEY_S) == GLFW_PRESS) moveDir.y -= 1.0f;
    if (glfwGetKey(window, GLFW_KEY_A) == GLFW_PRESS) moveDir.x -= 1.0f;
    if (glfwGetKey(window, GLFW_KEY_D) == GLFW_PRESS) moveDir.x += 1.0f;

    if (glm::length(moveDir) > 0.0f) {
        moveDir = glm::normalize(moveDir);
        playerPos += moveDir * playerSpeed * deltaTime;
    }

    // Pressione del tasto SPAZIO per raccogliere o nutrire Calcifer
    bool spaceDown = (glfwGetKey(window, GLFW_KEY_SPACE) == GLFW_PRESS);
    if (spaceDown && !spacePressedLastFrame) {
        handleSpaceAction();
    }
    spacePressedLastFrame = spaceDown;
}

// glfw: whenever the window size changed (by OS or user resize) this callback function executes [Example_00, Slide 04.2 - pagina 18]
void framebuffer_size_callback(GLFWwindow* window, int width, int height)
{
    // Aggiorna il viewport per adattare la trasformazione da NDC a coordinate schermo [Slide 04.2 - pagina 16, 44]
    glViewport(0, 0, width, height);
    // Salva le nuove dimensioni per far corrispondere le coordinate del cursore al viewport (screenToWorld)
    windowWidth = width;
    windowHeight = height;
}
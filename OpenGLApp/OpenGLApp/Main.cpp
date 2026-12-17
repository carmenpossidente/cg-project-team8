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
#include <map>
#include <string>

// FreeType per il rendering del testo [Slide 9.3 - Text rendering, FreeType]
#include <ft2build.h>
#include FT_FREETYPE_H

void framebuffer_size_callback(GLFWwindow * window, int width, int height);
void processInput(GLFWwindow* window);

// Funzioni di interazione per prossimità (World Space) 
void handleSpaceAction();
bool tryPickupProximity();
bool tryFeedProximity();
void updateNearbyItem();

// Rendering del testo con FreeType [Slide 9.3 - Text rendering]
bool initText(const std::string& fontPath);
void RenderText(Shader& s, const std::string& text, float x, float y, float scale, glm::vec3 color);
float TextWidth(const std::string& text, float scale);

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

// Indice dell'oggetto più vicino al giocatore, entro il raggio di interazione (-1 = nessuno)
int hoveredItemIndex = -1;

// Timer di partita: allo scadere la partita si interrompe e compare "GAME OVER"
const float GAME_DURATION = 60.0f; // durata della partita in secondi
float gameStartTime = 0.0f;
float timeLeft = GAME_DURATION;
bool gameOver = false;
bool gameWon = false; // vero quando tutti gli oggetti sono stati dati a Calcifer: il timer si ferma

// Dati di ogni glifo caricato con FreeType [Slide 9.3 - Text rendering, pagina 11]
struct Character {
    unsigned int TextureID; // ID handle della texture del glifo
    glm::ivec2 Size;        // Dimensione del glifo
    glm::ivec2 Bearing;     // Offset dalla baseline all'angolo in alto a sinistra del glifo
    unsigned int Advance;   // Distanza orizzontale (in 1/64 pixel) per passare al glifo successivo
};
std::map<char, Character> Characters;
unsigned int textVAO = 0, textVBO = 0;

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

    // Shader dedicato al testo (text.vs / text.fs) [Slide 9.3 - Text rendering, Shaders]
    // La proiezione e' ortografica in coordinate schermo (pixel), con origine in basso a sinistra
    Shader textShader("text.vs", "text.fs");
    glm::mat4 textProjection = glm::ortho(0.0f, static_cast<float>(SCR_WIDTH), 0.0f, static_cast<float>(SCR_HEIGHT));
    textShader.use();
    textShader.setMat4("projection", textProjection);
    textShader.setInt("text", 0);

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

    // Carica il font TrueType e genera una texture per ognuno dei primi 128 caratteri ASCII [Slide 9.3 - Text rendering, FreeType]
    if (!initText("Fonts/BlackOpsOne-Regular.ttf"))
    {
        glfwTerminate();
        return -1;
    }

    // Il timer parte qui, dopo tutti i caricamenti, subito prima del render loop
    gameStartTime = static_cast<float>(glfwGetTime());

    // render loop: disegna continuamente i frame finché non viene richiesta la chiusura della finestra [Example_00, Example_02, Slide 04.2 - pagina 19]
    while (!glfwWindowShouldClose(window))
    {

        // Aggiorna deltaTime tra frame corrente e precedente per movimenti uniformi su qualsiasi hardware [Example_17, Slide 06 - pagina 57-58]
        float currentFrame = static_cast<float>(glfwGetTime());
        deltaTime = currentFrame - lastFrame;
        lastFrame = currentFrame;

        // Aggiorna il timer: allo scadere la partita termina, se invece tutti gli oggetti sono stati consegnati
        // si vince e il timer resta fermo all'ultimo valore. In entrambi i casi l'input viene bloccato (vedi processInput)
        if (!gameOver && !gameWon)
        {
            if (fedCount >= static_cast<int>(items.size()))
            {
                gameWon = true;
                std::cout << "HAI VINTO! Tempo rimasto: " << timeLeft << " s" << std::endl;
            }
            else
            {
                timeLeft = GAME_DURATION - (currentFrame - gameStartTime);
                if (timeLeft <= 0.0f)
                {
                    timeLeft = 0.0f;
                    gameOver = true;
                    std::cout << "GAME OVER! Oggetti dati a Calcifer: " << fedCount << "/" << items.size() << std::endl;
                }
            }
        }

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
                // Evidenzia l'oggetto vicino al giocatore con una scala maggiore e un colore più chiaro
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

        // Fine partita (game over o vittoria): velo scuro semitrasparente su tutta la scena (ourShader e VAO del quad sono ancora attivi)
        if (gameOver || gameWon)
        {
            model = glm::mat4(1.0f);
            model = glm::scale(model, glm::vec3(2.0f * WORLD_HALF_W + 1.0f, 2.0f * WORLD_HALF_H + 1.0f, 1.0f));
            ourShader.setMat4("transform", model);
            ourShader.setVec4("ourColor", glm::vec4(0.0f, 0.0f, 0.0f, 0.65f));
            glDrawElements(GL_TRIANGLES, 6, GL_UNSIGNED_INT, 0);
        }

        // HUD: timer in alto a sinistra, rosso negli ultimi 10 secondi [Slide 9.3 - Text rendering, Render line of text]
        const float screenH = static_cast<float>(SCR_HEIGHT);
        const float screenW = static_cast<float>(SCR_WIDTH);
        glm::vec3 timerColor = gameWon ? glm::vec3(0.35f, 0.90f, 0.35f) : (timeLeft <= 10.0f) ? glm::vec3(1.0f, 0.25f, 0.20f) : glm::vec3(1.0f);
        RenderText(textShader, "Tempo: " + std::to_string(static_cast<int>(std::ceil(timeLeft))), 20.0f, screenH - 45.0f, 0.8f, timerColor);

        if (gameOver)
        {
            const std::string title = "GAME OVER";
            const std::string score = "Calcifer ha ricevuto " + std::to_string(fedCount) + "/" + std::to_string(items.size()) + " oggetti";
            const std::string hint = "Premi ESC per uscire";

            RenderText(textShader, title, (screenW - TextWidth(title, 2.5f)) * 0.5f, screenH * 0.5f, 2.5f, glm::vec3(0.95f, 0.25f, 0.20f));
            RenderText(textShader, score, (screenW - TextWidth(score, 0.8f)) * 0.5f, screenH * 0.5f - 55.0f, 0.8f, glm::vec3(1.0f, 0.72f, 0.20f));
            RenderText(textShader, hint, (screenW - TextWidth(hint, 0.6f)) * 0.5f, screenH * 0.5f - 95.0f, 0.6f, glm::vec3(0.8f));
        }
        else if (gameWon)
        {
            const std::string title = "HAI VINTO!";
            const std::string info = "Calcifer e' sazio! Tempo rimasto: " + std::to_string(static_cast<int>(std::ceil(timeLeft))) + " s";
            const std::string hint = "Premi ESC per uscire";

            RenderText(textShader, title, (screenW - TextWidth(title, 2.5f)) * 0.5f, screenH * 0.5f, 2.5f, glm::vec3(0.35f, 0.90f, 0.35f));
            RenderText(textShader, info, (screenW - TextWidth(info, 0.8f)) * 0.5f, screenH * 0.5f - 55.0f, 0.8f, glm::vec3(1.0f, 0.72f, 0.20f));
            RenderText(textShader, hint, (screenW - TextWidth(hint, 0.6f)) * 0.5f, screenH * 0.5f - 95.0f, 0.6f, glm::vec3(0.8f));
        }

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
    glDeleteProgram(textShader.ID);
    glDeleteVertexArrays(1, &textVAO);
    glDeleteBuffers(1, &textVBO);

    // glfw: terminate, clearing all previously allocated GLFW resources [Example_00, Slide 04.2 - pagina 23]
    glfwTerminate();
    return 0;
}

// Raccoglie l'oggetto se il personaggio e' vicino (World Space)
bool tryPickupProximity()
{
    if (carriedItemIndex != -1) return false; // Ha gia' un oggetto in mano

    for (size_t i = 0; i < items.size(); i++)
    {
        if (!items[i].collected && !items[i].fedToCalcifer)
        {
            float dist = glm::length(playerPos - items[i].pos); // Distanza tra vettori [Slide 06]
            if (dist < 0.6f)
            {
                carriedItemIndex = static_cast<int>(i);
                items[i].collected = true;
                std::cout << "Raccolto oggetto #" << i << std::endl;
                return true;
            }
        }
    }
    return false;
}

// Nutre Calcifer se il personaggio e' vicino al caminetto
bool tryFeedProximity()
{
    if (carriedItemIndex == -1) return false;

    float distCalcifer = glm::length(playerPos - hearthPos); // Distanza da Calcifer [Slide 06]
    if (distCalcifer < 0.8f)
    {
        items[carriedItemIndex].fedToCalcifer = true;
        carriedItemIndex = -1;
        fedCount++;
        std::cout << "Calcifer nutrito! (" << fedCount << "/" << items.size() << ")" << std::endl;
        return true;
    }
    return false;
}

// Gestisce l'azione quando si preme SPAZIO
void handleSpaceAction()
{
    if (carriedItemIndex != -1) {
        tryFeedProximity();   // Se ha un oggetto -> nutre Calcifer
    }
    else {
        tryPickupProximity(); // Se ha le mani libere -> raccoglie oggetto vicino
    }
}

// Evidenzia l'oggetto piu' vicino al personaggio
void updateNearbyItem()
{
    hoveredItemIndex = -1;
    float time = static_cast<float>(glfwGetTime());
    float minDistance = 0.6f;

    for (size_t i = 0; i < items.size(); i++)
    {
        if (items[i].collected || items[i].fedToCalcifer)
            continue;

        glm::vec2 drawPos = items[i].pos + glm::vec2(0.0f, itemFloatOffset(items[i], time));
        float dist = glm::length(playerPos - drawPos);

        if (dist < minDistance)
        {
            minDistance = dist;
            hoveredItemIndex = static_cast<int>(i); // Oggetto evidenziato
        }
    }
}

// process all input: query GLFW whether relevant keys are pressed/released this frame and react accordingly [Example_01]
void processInput(GLFWwindow* window)
{
    if (glfwGetKey(window, GLFW_KEY_ESCAPE) == GLFW_PRESS)
        glfwSetWindowShouldClose(window, true);

    // A partita finita (timer scaduto o vittoria) resta attivo solo ESC: niente movimento, niente raccolta/consegna oggetti
    if (gameOver || gameWon)
        return;

    // 1. Calcolo direzione dai tasti WASD
    glm::vec2 moveDir(0.0f);
    if (glfwGetKey(window, GLFW_KEY_W) == GLFW_PRESS) moveDir.y += 1.0f;
    if (glfwGetKey(window, GLFW_KEY_S) == GLFW_PRESS) moveDir.y -= 1.0f;
    if (glfwGetKey(window, GLFW_KEY_A) == GLFW_PRESS) moveDir.x -= 1.0f;
    if (glfwGetKey(window, GLFW_KEY_D) == GLFW_PRESS) moveDir.x += 1.0f;

    if (glm::length(moveDir) > 0.0f)
    {
        moveDir = glm::normalize(moveDir); // Normalizzazione vettore
        glm::vec2 nextPos = playerPos + moveDir * playerSpeed * deltaTime;

        // 2. COLLISIONE CON I 4 MURI DELLA STANZA (allineati ai muri in roomBlocks + raggio giocatore)
        float halfPlayer = playerSize * 0.5f;
        float minX = -3.055f + halfPlayer; // muro sinistro: center.x (-3.18) + halfW (0.125) = -3.055
        float maxX = 3.055f - halfPlayer; // muro destro:   center.x ( 3.18) - halfW (0.125) =  3.055
        float minY = -3.425f + halfPlayer; // muro basso:    center.y (-3.55) + halfH (0.125) = -3.425
        float maxY = 3.425f - halfPlayer; // muro alto:     center.y ( 3.55) - halfH (0.125) =  3.425

        nextPos.x = glm::clamp(nextPos.x, minX, maxX);
        nextPos.y = glm::clamp(nextPos.y, minY, maxY);

        playerPos = nextPos;
    }

    // Pressione del tasto SPAZIO per raccogliere oggetti o nutrire Calcifer
    static bool spacePressedLastFrame = false;
    bool spaceDown = (glfwGetKey(window, GLFW_KEY_SPACE) == GLFW_PRESS);
    if (spaceDown && !spacePressedLastFrame) {
        handleSpaceAction();
    }
    spacePressedLastFrame = spaceDown;

    // Aggiorna l'evidenziazione dell'oggetto vicino
    updateNearbyItem();
}
// glfw: whenever the window size changed (by OS or user resize) this callback function executes [Example_00, Slide 04.2 - pagina 18]
void framebuffer_size_callback(GLFWwindow* window, int width, int height)
{
    // Aggiorna il viewport per adattare la trasformazione da NDC a coordinate schermo [Slide 04.2 - pagina 16, 44]
    glViewport(0, 0, width, height);
}

// Carica il font con FreeType e genera una texture GL_RED per ogni carattere ASCII [Slide 9.3 - Text rendering, FreeType, pagine 7-17]
bool initText(const std::string& fontPath)
{
    FT_Library ft;
    if (FT_Init_FreeType(&ft))
    {
        std::cout << "ERROR::FREETYPE: Could not init FreeType Library" << std::endl;
        return false;
    }

    FT_Face face;
    if (FT_New_Face(ft, fontPath.c_str(), 0, &face))
    {
        std::cout << "ERROR::FREETYPE: Failed to load font: " << fontPath << std::endl;
        FT_Done_FreeType(ft);
        return false;
    }

    FT_Set_Pixel_Sizes(face, 0, 48); // larghezza 0 = calcolata dall'altezza

    glPixelStorei(GL_UNPACK_ALIGNMENT, 1); // le bitmap sono a 1 byte per pixel: disabilita l'allineamento a 4 byte
    for (unsigned char c = 0; c < 128; c++)
    {
        if (FT_Load_Char(face, c, FT_LOAD_RENDER))
        {
            std::cout << "ERROR::FREETYTPE: Failed to load Glyph" << std::endl;
            continue;
        }

        unsigned int texture;
        glGenTextures(1, &texture);
        glBindTexture(GL_TEXTURE_2D, texture);
        glTexImage2D(GL_TEXTURE_2D, 0, GL_RED, face->glyph->bitmap.width, face->glyph->bitmap.rows, 0, GL_RED, GL_UNSIGNED_BYTE, face->glyph->bitmap.buffer);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);

        Character character = {
            texture,
            glm::ivec2(face->glyph->bitmap.width, face->glyph->bitmap.rows),
            glm::ivec2(face->glyph->bitmap_left, face->glyph->bitmap_top),
            static_cast<unsigned int>(face->glyph->advance.x)
        };
        Characters.insert(std::pair<char, Character>(c, character));
    }
    glBindTexture(GL_TEXTURE_2D, 0);

    FT_Done_Face(face);
    FT_Done_FreeType(ft);

    // VAO/VBO dinamici per il quad di ogni carattere: 6 vertici x (2 pos + 2 tex) float [Slide 9.3 - Text rendering, pagina 17]
    glGenVertexArrays(1, &textVAO);
    glGenBuffers(1, &textVBO);
    glBindVertexArray(textVAO);
    glBindBuffer(GL_ARRAY_BUFFER, textVBO);
    glBufferData(GL_ARRAY_BUFFER, sizeof(float) * 6 * 4, NULL, GL_DYNAMIC_DRAW);
    glEnableVertexAttribArray(0);
    glVertexAttribPointer(0, 4, GL_FLOAT, GL_FALSE, 4 * sizeof(float), 0);
    glBindBuffer(GL_ARRAY_BUFFER, 0);
    glBindVertexArray(0);
    return true;
}

// Larghezza in pixel di una stringa: serve per centrarla sullo schermo
float TextWidth(const std::string& text, float scale)
{
    float w = 0.0f;
    for (char c : text)
    {
        auto it = Characters.find(c);
        if (it != Characters.end())
            w += (it->second.Advance >> 6) * scale; // advance e' in 1/64 di pixel
    }
    return w;
}

// Disegna una stringa con un quad texturizzato per carattere [Slide 9.3 - Text rendering, Render line of text]
// (x, y) e' l'origine della prima lettera sulla baseline, in pixel dal basso a sinistra
void RenderText(Shader& s, const std::string& text, float x, float y, float scale, glm::vec3 color)
{
    s.use();
    s.setVec3("textColor", color);
    glActiveTexture(GL_TEXTURE0);
    glBindVertexArray(textVAO);

    for (char c : text)
    {
        auto it = Characters.find(c);
        if (it == Characters.end())
            continue;
        const Character& ch = it->second;

        float xpos = x + ch.Bearing.x * scale;
        float ypos = y - (ch.Size.y - ch.Bearing.y) * scale; // i glifi come 'g' o 'p' scendono sotto la baseline
        float w = ch.Size.x * scale;
        float h = ch.Size.y * scale;

        // 6 vertici (2 triangoli) che formano il quad del carattere: <pos.x, pos.y, tex.s, tex.t>
        float quad[6][4] = {
            { xpos,     ypos + h, 0.0f, 0.0f },
            { xpos,     ypos,     0.0f, 1.0f },
            { xpos + w, ypos,     1.0f, 1.0f },

            { xpos,     ypos + h, 0.0f, 0.0f },
            { xpos + w, ypos,     1.0f, 1.0f },
            { xpos + w, ypos + h, 1.0f, 0.0f }
        };

        glBindTexture(GL_TEXTURE_2D, ch.TextureID);
        glBindBuffer(GL_ARRAY_BUFFER, textVBO);
        glBufferSubData(GL_ARRAY_BUFFER, 0, sizeof(quad), quad);
        glBindBuffer(GL_ARRAY_BUFFER, 0);
        glDrawArrays(GL_TRIANGLES, 0, 6);

        x += (ch.Advance >> 6) * scale; // avanza verso il glifo successivo (1/64 pixel -> pixel)
    }
    glBindVertexArray(0);
    glBindTexture(GL_TEXTURE_2D, 0);
}

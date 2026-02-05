// =======================================================
// KLIMA UREĐAJ - OpenGL 3.3 2D SIMULACIJA
// =======================================================
// Aplikacija simulira rad klima uređaja sa sledećim funkcionalnostima:
// - Uključivanje/isključivanje preko LED indikatora
// - Podešavanje željene temperature (strelica gore/dole)
// - Automatsko hlađenje/grejanje u odnosu na izmerenu temperaturu
// - Animacija otvaranja/zatvaranja prečage (flap)
// - Rotacija ventilatora proporcionalna intenzitetu rada
// - Kapanje vode u lavor kada je klima uključena
// - Talasi na površini vode kada kapljica padne
// - Čestice hladnog vazduha tokom hlađenja
// - Tri ekrana: izmerena temperatura, željena temperatura, status ikona
// - Sleep mod (S taster) - automatsko isključivanje posle 10 sekundi
// =======================================================

#include <glad/glad.h>  // GLAD loader za OpenGL funkcije
#define GLFW_INCLUDE_NONE
#include <GLFW/glfw3.h>  // GLFW za prozor i input
#include <iostream>      // I/O operacije
#include <cmath>         // Matematičke funkcije (sin, cos, exp)
#include <chrono>        // Vremenske operacije za frame limiter
#include <thread>        // Sleep za frame limiter
#include <vector>        // Dinamički nizovi za kapljice i čestice
#include <cstdlib>       // Rand funkcije
#include <cstring>       // String operacije
#define STB_IMAGE_IMPLEMENTATION
#include <stb_image.h>   // Učitavanje PNG slika (teksture)

// ===============================
// VERTEX SHADER
// ===============================
// Shader koji transformiše 2D koordinate i omogućava rotaciju oko proizvoljne tačke
// - aPos: 2D pozicija vertexa (x, y)
// - aTexCoord: 2D teksturne koordinate (u, v)
// - uRotation: ugao rotacije u radijanima
// - uRotationCenter: centar rotacije (x, y)
// - Izlaz: gl_Position (NDC koordinate) i TexCoord (prosleđuje se fragment shaderu)
const char* vertexShaderSource = "#version 330 core\n"
    "layout (location = 0) in vec2 aPos;\n"           // Ulazna pozicija vertexa
    "layout (location = 1) in vec2 aTexCoord;\n"      // Ulazne teksturne koordinate
    "uniform float uRotation;\n"                        // Ugao rotacije
    "uniform vec2 uRotationCenter;\n"                  // Centar rotacije
    "out vec2 TexCoord;\n"                             // Prosleđuje teksturne koordinate fragment shaderu
    "void main()\n"
    "{\n"
    "   vec2 pos = aPos - uRotationCenter;\n"          // Pomeramo koordinate tako da je centar rotacije u (0,0)
    "   float cosR = cos(uRotation);\n"                // Kosinus ugla rotacije
    "   float sinR = sin(uRotation);\n"                // Sinus ugla rotacije
    "   float x = pos.x * cosR - pos.y * sinR;\n"      // Rotacija oko Z ose (matrica rotacije)
    "   float y = pos.x * sinR + pos.y * cosR;\n"      // Rotacija oko Z ose
    "   gl_Position = vec4(x + uRotationCenter.x, y + uRotationCenter.y, 0.0, 1.0);\n"  // Vraćamo na originalnu poziciju i postavljamo NDC koordinate
    "   TexCoord = aTexCoord;\n"                       // Prosleđujemo teksturne koordinate
    "}\0";

// ===============================
// FRAGMENT SHADER
// ===============================
// Shader koji određuje boju svakog piksela
// - uColor: RGBA boja (koristi se za solid boje ili kao multiplikator za teksture)
// - uTexture: 2D tekstura (sampler)
// - uUseTexture: flag koji određuje da li koristiti teksturu ili samo boju
// - TexCoord: teksturne koordinate primljene od vertex shadera
// - Izlaz: FragColor (finalna boja piksela)
const char* fragmentShaderSource = "#version 330 core\n"
    "out vec4 FragColor;\n"                            // Izlazna boja fragmenta
    "uniform vec4 uColor;\n"                            // Uniformna boja (r, g, b, a)
    "uniform sampler2D uTexture;\n"                    // Uniformna 2D tekstura
    "uniform bool uUseTexture;\n"                      // Flag: koristi teksturu ili ne
    "in vec2 TexCoord;\n"                              // Teksturne koordinate od vertex shadera
    "void main()\n"
    "{\n"
    "   if (uUseTexture)\n"                            // Ako je tekstura aktivna
    "       FragColor = texture(uTexture, TexCoord) * uColor;\n"  // Uzmi boju iz teksture i pomnoži sa uColor
    "   else\n"                                        // Ako nije tekstura
    "       FragColor = uColor;\n"                     // Koristi samo uniformnu boju
    "}\0";

// ===============================
// GLOBALNE PROMENLJIVE - INPUT
// ===============================
double mouseX = 0.0;        // X koordinata miša u pikselima
double mouseY = 0.0;        // Y koordinata miša u pikselima
bool mousePressed = false;  // Flag: da li je levi taster miša pritisnut

// ===============================
// GLOBALNE PROMENLJIVE - LAVOR
// ===============================
float basinFill = 0.0f;      // Trenutna visina vode u lavoru (0.0 = prazan, basinMax = pun)
float basinMax = 0.4f;      // Maksimalna visina vode u lavoru
double lastBasinTick = 0.0; // Vreme poslednjeg ažuriranja lavora
bool basinFull = false;     // Flag: da li je lavor pun (klima se automatski isključuje)

// ===============================
// OPENGL KONSTANTE
// ===============================
// Definicije OpenGL konstanti koje nisu dostupne kroz GLAD
#define GL_TEXTURE0 0x84C0              // Teksturni slot 0
#define GL_TEXTURE_2D 0x0DE1            // 2D tekstura target
#define GL_RGBA 0x1908                  // RGBA format
#define GL_UNSIGNED_BYTE 0x1401         // Unsigned byte tip podataka
#define GL_NEAREST 0x2600               // Nearest filtering (bez interpolacije)
#define GL_LINEAR 0x2601                // Linear filtering (sa interpolacijom)
#define GL_TEXTURE_MIN_FILTER 0x2801    // Filter za minifikaciju teksture
#define GL_TEXTURE_MAG_FILTER 0x2800    // Filter za magnifikaciju teksture
#define GL_BLEND 0x0BE2                 // Blend (providnost) capability
#define GL_SRC_ALPHA 0x0302             // Source alpha blend faktor
#define GL_ONE_MINUS_SRC_ALPHA 0x0303   // One minus source alpha blend faktor

// ===============================
// OPENGL FUNKCIJE - TIPOVI I POINTERI
// ===============================
// Tipovi funkcija za OpenGL operacije koje nisu dostupne kroz GLAD
// Ove funkcije se učitavaju dinamički preko glfwGetProcAddress
typedef void (APIENTRY *PFNGLACTIVETEXTUREPROC)(GLenum texture);              // Aktivira teksturni slot
typedef void (APIENTRY *PFNGLBINDTEXTUREPROC)(GLenum target, GLuint texture); // Veže teksturu
typedef void (APIENTRY *PFNGLGENTEXTURESPROC)(GLsizei n, GLuint *textures);   // Generiše teksturne ID-eve
typedef void (APIENTRY *PFNGLTEXIMAGE2DPROC)(GLenum target, GLint level, GLint internalformat, GLsizei width, GLsizei height, GLint border, GLenum format, GLenum type, const void *pixels);  // Učitava podatke u teksturu
typedef void (APIENTRY *PFNGLTEXPARAMETERIPROC)(GLenum target, GLenum pname, GLint param);  // Postavlja parametre teksture
typedef void (APIENTRY *PFNGLDELETETEXTURESPROC)(GLsizei n, const GLuint *textures);  // Briše teksture
typedef void (APIENTRY *PFNGLENABLEPROC)(GLenum cap);                        // Uključuje OpenGL capability
typedef void (APIENTRY *PFNGLDISABLEPROC)(GLenum cap);                       // Isključuje OpenGL capability
typedef void (APIENTRY *PFNGLBLENDFUNCPROC)(GLenum sfactor, GLenum dfactor); // Postavlja blend funkciju

// Pointeri na OpenGL funkcije (inicijalizuju se u main())
PFNGLACTIVETEXTUREPROC glActiveTexture = nullptr;      // Aktivira teksturni slot
PFNGLBINDTEXTUREPROC glBindTexture = nullptr;          // Veže teksturu
PFNGLGENTEXTURESPROC glGenTextures = nullptr;          // Generiše teksturne ID-eve
PFNGLTEXIMAGE2DPROC glTexImage2D = nullptr;           // Učitava podatke u teksturu
PFNGLTEXPARAMETERIPROC glTexParameteri = nullptr;     // Postavlja parametre teksture
PFNGLDELETETEXTURESPROC glDeleteTextures = nullptr;    // Briše teksture
PFNGLENABLEPROC glEnable = nullptr;                   // Uključuje OpenGL capability
PFNGLDISABLEPROC glDisable = nullptr;                  // Isključuje OpenGL capability
PFNGLBLENDFUNCPROC glBlendFunc = nullptr;              // Postavlja blend funkciju

// ===============================
// STRUKTURE I PROMENLJIVE - KAPLJICE
// ===============================
// Struktura koja predstavlja jednu kapljicu vode
struct Drop {
    float posX;  // X pozicija kapljice u NDC koordinatama
    float posY;  // Y pozicija kapljice u NDC koordinatama
    float velX;  // X komponenta brzine
    float velY;  // Y komponenta brzine (negativna = pada nadole)
};

std::vector<Drop> drops;        // Lista svih aktivnih kapljica
double lastDropTime = 0.0;      // Vreme kada je poslednja kapljica kreirana
float gravity = 2.5f;            // Ubrzanje gravitacije za kapljice

// ===============================
// PROMENLJIVE - TALASI (RIPPLE)
// ===============================
float rippleTimer = 1000.0f;     // Timer za animaciju talasa (velika vrednost = nema talasa)
float rippleX = 0.0f;            // X pozicija gde je kapljica pala (centar talasa)
float rippleAmplitude = 0.0f;    // Amplitude talasa (0.0 = nema talasa, 1.0 = maksimalna)

// ===============================
// STRUKTURE I PROMENLJIVE - ČESTICE
// ===============================
// Struktura koja predstavlja jednu česticu hladnog vazduha
struct Particle {
    float posX;   // X pozicija čestice u NDC koordinatama
    float posY;   // Y pozicija čestice u NDC koordinatama
    float velX;   // X komponenta brzine
    float velY;   // Y komponenta brzine
    float life;   // Život čestice (1.0 = nova, 0.0 = nestala, koristi se za alpha)
};

std::vector<Particle> particles;  // Lista svih aktivnih čestica
double lastParticleSpawn = 0.0;   // Vreme kada je poslednja čestica kreirana

// ===============================
// CALLBACK FUNKCIJE
// ===============================
// Callback funkcija koja se poziva kada korisnik pritisne taster miša
// Postavlja globalni flag mousePressed na true
void mouseButtonCallback(GLFWwindow* window, int button, int action, int mods)
{
    if (button == GLFW_MOUSE_BUTTON_LEFT && action == GLFW_PRESS)  // Levi taster, pritisnut
    {
        mousePressed = true;  // Postavi flag da je miš pritisnut
    }
}

// ===============================
// FUNKCIJA: KREIRANJE SHADER PROGRAMA
// ===============================
// Kompajlira vertex i fragment shader, linkuje ih u program i vraća ID programa
// Ako dođe do greške, ispisuje poruku u konzolu
GLuint createShaderProgram()
{
    // Kreiranje i kompajliranje vertex shadera
    GLuint vertexShader = glCreateShader(GL_VERTEX_SHADER);  // Kreiraj vertex shader objekat
    glShaderSource(vertexShader, 1, &vertexShaderSource, NULL);  // Postavi izvorni kod
    glCompileShader(vertexShader);  // Kompajliraj shader

    GLint success;           // Status kompajliranja
    GLchar infoLog[512];      // Buffer za poruke o greškama
    glGetShaderiv(vertexShader, GL_COMPILE_STATUS, &success);  // Proveri da li je kompajliranje uspešno
    if (!success)
    {
        glGetShaderInfoLog(vertexShader, 512, NULL, infoLog);  // Uzmi poruku o grešci
        std::cout << "Greška: Kompajliranje vertex shader-a\n" << infoLog << std::endl;  // Ispiši grešku
    }

    // Kreiranje i kompajliranje fragment shadera
    GLuint fragmentShader = glCreateShader(GL_FRAGMENT_SHADER);  // Kreiraj fragment shader objekat
    glShaderSource(fragmentShader, 1, &fragmentShaderSource, NULL);  // Postavi izvorni kod
    glCompileShader(fragmentShader);  // Kompajliraj shader

    glGetShaderiv(fragmentShader, GL_COMPILE_STATUS, &success);  // Proveri da li je kompajliranje uspešno
    if (!success)
    {
        glGetShaderInfoLog(fragmentShader, 512, NULL, infoLog);  // Uzmi poruku o grešci
        std::cout << "Greška: Kompajliranje fragment shader-a\n" << infoLog << std::endl;  // Ispiši grešku
    }

    // Linkovanje shadera u program
    GLuint shaderProgram = glCreateProgram();  // Kreiraj shader program
    glAttachShader(shaderProgram, vertexShader);    // Dodaj vertex shader
    glAttachShader(shaderProgram, fragmentShader);  // Dodaj fragment shader
    glLinkProgram(shaderProgram);  // Linkuj program

    glGetProgramiv(shaderProgram, GL_LINK_STATUS, &success);  // Proveri da li je linkovanje uspešno
    if (!success)
    {
        glGetProgramInfoLog(shaderProgram, 512, NULL, infoLog);  // Uzmi poruku o grešci
        std::cout << "Greška: Linkovanje shader programa\n" << infoLog << std::endl;  // Ispiši grešku
    }

    // Oslobodi memoriju (shader objekti više nisu potrebni nakon linkovanja)
    glDeleteShader(vertexShader);
    glDeleteShader(fragmentShader);

    return shaderProgram;  // Vrati ID shader programa
}

// ===============================
// STRUKTURA: PRAVOUGAONIK
// ===============================
// Struktura koja čuva OpenGL resurse i parametre za pravougaonik
struct Rectangle {
    GLuint VAO;      // Vertex Array Object - čuva konfiguraciju vertex atributa
    GLuint VBO;      // Vertex Buffer Object - čuva podatke o vertexima
    float centerX;   // X koordinata centra pravougaonika u NDC
    float centerY;   // Y koordinata centra pravougaonika u NDC
    float width;     // Širina pravougaonika u NDC
    float height;    // Visina pravougaonika u NDC
};

// ===============================
// FUNKCIJA: KREIRANJE PRAVOUGAONIKA
// ===============================
// Kreira pravougaonik sa centrom u (centerX, centerY) i dimenzijama width x height
// Generiše VAO i VBO sa vertex podacima (pozicija + teksturne koordinate)
// Format vertexa: [x, y, u, v] - 4 float-a po vertexu
Rectangle createRectangle(float centerX, float centerY, float width, float height)
{
    Rectangle rect;
    rect.centerX = centerX;   // Sačuvaj centar X
    rect.centerY = centerY;   // Sačuvaj centar Y
    rect.width = width;       // Sačuvaj širinu
    rect.height = height;     // Sačuvaj visinu

    float halfWidth = width * 0.5f;    // Polovina širine (za izračunavanje uglova)
    float halfHeight = height * 0.5f;  // Polovina visine

    // Definiši 4 vertexa pravougaonika (TRIANGLE_STRIP format):
    // Donji levi, donji desni, gornji levi, gornji desni
    // Svaki vertex ima: [x, y, u, v] gde su (u, v) teksturne koordinate
    float vertices[] = {
        centerX - halfWidth, centerY - halfHeight, 0.0f, 0.0f,  // Donji levi ugao (u=0, v=0)
        centerX + halfWidth, centerY - halfHeight, 1.0f, 0.0f,  // Donji desni ugao (u=1, v=0)
        centerX - halfWidth, centerY + halfHeight, 0.0f, 1.0f,  // Gornji levi ugao (u=0, v=1)
        centerX + halfWidth, centerY + halfHeight, 1.0f, 1.0f   // Gornji desni ugao (u=1, v=1)
    };

    // Generiši VAO i VBO
    glGenVertexArrays(1, &rect.VAO);  // Kreiraj VAO
    glGenBuffers(1, &rect.VBO);       // Kreiraj VBO

    // Konfiguriši VAO
    glBindVertexArray(rect.VAO);                    // Aktiviraj VAO
    glBindBuffer(GL_ARRAY_BUFFER, rect.VBO);        // Aktiviraj VBO
    glBufferData(GL_ARRAY_BUFFER, sizeof(vertices), vertices, GL_STATIC_DRAW);  // Učitaj podatke u VBO

    // Konfiguriši vertex atribut 0 (pozicija): 2 float-a, offset 0
    glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, 4 * sizeof(float), (void*)0);
    glEnableVertexAttribArray(0);
    
    // Konfiguriši vertex atribut 1 (teksturne koordinate): 2 float-a, offset 2*sizeof(float)
    glVertexAttribPointer(1, 2, GL_FLOAT, GL_FALSE, 4 * sizeof(float), (void*)(2 * sizeof(float)));
    glEnableVertexAttribArray(1);

    // Odveži buffer i VAO
    glBindBuffer(GL_ARRAY_BUFFER, 0);
    glBindVertexArray(0);

    return rect;  // Vrati strukturu sa VAO/VBO ID-evima
}

// ===============================
// FUNKCIJA: CRTAANJE PRAVOUGAONIKA (SOLID BOJA)
// ===============================
// Renderuje pravougaonik sa solid bojom (bez teksture)
// Postavlja uniforme u shaderu i poziva glDrawArrays
void drawRectangle(GLuint shaderProgram, const Rectangle& rect, float r, float g, float b, float a)
{
    // Postavi uniformu za boju (RGBA)
    GLint colorLocation = glGetUniformLocation(shaderProgram, "uColor");
    glUniform4f(colorLocation, r, g, b, a);

    // Isključi teksturu (koristi samo boju)
    GLint useTextureLocation = glGetUniformLocation(shaderProgram, "uUseTexture");
    glUniform1i(useTextureLocation, 0);

    // Postavi rotaciju na 0 (bez rotacije)
    GLint rotationLocation = glGetUniformLocation(shaderProgram, "uRotation");
    glUniform1f(rotationLocation, 0.0f);

    // Postavi centar rotacije na (0, 0)
    GLint rotationCenterLocation = glGetUniformLocation(shaderProgram, "uRotationCenter");
    glUniform2f(rotationCenterLocation, 0.0f, 0.0f);

    // Renderuj pravougaonik
    glBindVertexArray(rect.VAO);                    // Aktiviraj VAO
    glDrawArrays(GL_TRIANGLE_STRIP, 0, 4);         // Crtaj 4 vertexa kao triangle strip
    glBindVertexArray(0);                          // Odveži VAO
}

// ===============================
// FUNKCIJA: CRTAANJE PRAVOUGAONIKA (SA TEKSTUROM)
// ===============================
// Renderuje pravougaonik sa teksturom
// Aktivira teksturu, postavlja uniforme i resetuje stanje nakon crtanja
void drawTexturedRectangle(GLuint shaderProgram, const Rectangle& rect, GLuint texture, float r, float g, float b, float a)
{
    // Aktiviraj VAO i VBO, konfiguriši vertex atribute
    glBindVertexArray(rect.VAO);
    glBindBuffer(GL_ARRAY_BUFFER, rect.VBO);
    
    // Postavi vertex atribut 0 (pozicija)
    glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, 4 * sizeof(float), (void*)0);
    glEnableVertexAttribArray(0);
    // Postavi vertex atribut 1 (teksturne koordinate)
    glVertexAttribPointer(1, 2, GL_FLOAT, GL_FALSE, 4 * sizeof(float), (void*)(2 * sizeof(float)));
    glEnableVertexAttribArray(1);

    // Postavi uniformu za boju (koristi se kao multiplikator za teksturu)
    GLint colorLocation = glGetUniformLocation(shaderProgram, "uColor");
    glUniform4f(colorLocation, r, g, b, a);

    // Uključi teksturu u shaderu
    GLint useTextureLocation = glGetUniformLocation(shaderProgram, "uUseTexture");
    glUniform1i(useTextureLocation, 1);

    // Aktiviraj teksturni slot 0 i veži teksturu
    GLint textureLocation = glGetUniformLocation(shaderProgram, "uTexture");
    glActiveTexture(GL_TEXTURE0);           // Aktiviraj teksturni slot 0
    glBindTexture(GL_TEXTURE_2D, texture);  // Veži teksturu
    glUniform1i(textureLocation, 0);         // Postavi sampler uniform na slot 0

    // Postavi rotaciju na 0
    GLint rotationLocation = glGetUniformLocation(shaderProgram, "uRotation");
    glUniform1f(rotationLocation, 0.0f);

    // Postavi centar rotacije na (0, 0)
    GLint rotationCenterLocation = glGetUniformLocation(shaderProgram, "uRotationCenter");
    glUniform2f(rotationCenterLocation, 0.0f, 0.0f);

    // Renderuj pravougaonik
    glDrawArrays(GL_TRIANGLE_STRIP, 0, 4);
    
    // Resetuj stanje: odveži buffer, VAO i teksturu, isključi teksturu u shaderu
    glBindBuffer(GL_ARRAY_BUFFER, 0);
    glBindVertexArray(0);
    glBindTexture(GL_TEXTURE_2D, 0);       // Odveži teksturu
    glUniform1i(useTextureLocation, 0);     // Resetuj flag za teksturu
}

// ===============================
// FUNKCIJA: CRTAANJE SEGMENTA (ZA 7-SEGMENT DISPLAY)
// ===============================
// Crtanje jednog segmenta 7-segment displaya
// Kreira privremeni VAO/VBO, crta segment i briše resurse
void drawSegment(GLuint shaderProgram, float x, float y, float w, float h)
{
    // Definiši 4 vertexa segmenta (mali pravougaonik)
    float vertices[] = {
        x - w * 0.5f, y - h * 0.5f, 0.0f, 0.0f,  // Donji levi
        x + w * 0.5f, y - h * 0.5f, 1.0f, 0.0f,  // Donji desni
        x - w * 0.5f, y + h * 0.5f, 0.0f, 1.0f,  // Gornji levi
        x + w * 0.5f, y + h * 0.5f, 1.0f, 1.0f   // Gornji desni
    };
    
    // Kreiraj privremeni VAO i VBO
    GLuint tempVAO, tempVBO;
    glGenVertexArrays(1, &tempVAO);
    glGenBuffers(1, &tempVBO);
    glBindVertexArray(tempVAO);
    glBindBuffer(GL_ARRAY_BUFFER, tempVBO);
    glBufferData(GL_ARRAY_BUFFER, sizeof(vertices), vertices, GL_STATIC_DRAW);
    
    // Konfiguriši vertex atribute
    glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, 4 * sizeof(float), (void*)0);
    glEnableVertexAttribArray(0);
    glVertexAttribPointer(1, 2, GL_FLOAT, GL_FALSE, 4 * sizeof(float), (void*)(2 * sizeof(float)));
    glEnableVertexAttribArray(1);
    
    // Postavi uniforme: bez teksture, bez rotacije
    GLint useTextureLocation = glGetUniformLocation(shaderProgram, "uUseTexture");
    glUniform1i(useTextureLocation, 0);
    GLint rotationLocation = glGetUniformLocation(shaderProgram, "uRotation");
    glUniform1f(rotationLocation, 0.0f);
    GLint rotationCenterLocation = glGetUniformLocation(shaderProgram, "uRotationCenter");
    glUniform2f(rotationCenterLocation, 0.0f, 0.0f);
    
    // Renderuj segment
    glDrawArrays(GL_TRIANGLE_STRIP, 0, 4);
    
    // Oslobodi privremene resurse
    glDeleteVertexArrays(1, &tempVAO);
    glDeleteBuffers(1, &tempVBO);
}

// ===============================
// FUNKCIJA: CRTAANJE 7-SEGMENT CIFRE
// ===============================
// Renderuje jednu cifru (0-9) koristeći 7-segment display
// Svaki segment se crta dva puta: prvo crna kontura (outline), zatim beli segment
// Segmenti su numerisani: 0=gornji, 1=gornji desni, 2=donji desni, 3=donji, 4=donji levi, 5=gornji levi, 6=srednji
void draw7SegmentDigit(GLuint shaderProgram, int digit, float x, float y, float size)
{
    // Proveri validnost cifre
    if (digit < 0 || digit > 9)
        return;
    
    // Tabela koja definiše koje segmente treba uključiti za svaku cifru (0-9)
    // Format: [segment0, segment1, segment2, segment3, segment4, segment5, segment6]
    bool segments[10][7] = {
        {1,1,1,1,1,1,0},  // 0: svi osim srednjeg
        {0,1,1,0,0,0,0},  // 1: samo gornji desni i donji desni
        {1,1,0,1,1,0,1},  // 2: gornji, gornji desni, donji, donji levi, srednji
        {1,1,1,1,0,0,1},  // 3: gornji, gornji desni, donji desni, donji, srednji
        {0,1,1,0,0,1,1},  // 4: gornji desni, donji desni, gornji levi, srednji
        {1,0,1,1,0,1,1},  // 5: gornji, donji desni, donji, gornji levi, srednji
        {1,0,1,1,1,1,1},  // 6: svi osim gornjeg desnog
        {1,1,1,0,0,0,0},  // 7: gornji, gornji desni, donji desni
        {1,1,1,1,1,1,1},  // 8: svi segmenti
        {1,1,1,1,0,1,1}   // 9: svi osim donjeg levog
    };
    
    // Izračunaj dimenzije segmenata
    float segW = size * 0.18f;              // Širina horizontalnih segmenata
    float segH = size * 0.12f;              // Visina vertikalnih segmenata
    float segThick = size * 0.045f;         // Debljina belog segmenta
    float outlineThick = segThick + size * 0.008f;  // Debljina crne konture (malo deblja)
    float centerX = x;                       // X centar cifre
    float centerY = y;                       // Y centar cifre
    
    GLint colorLocation = glGetUniformLocation(shaderProgram, "uColor");
    
    // Segment 0: gornji horizontalni
    if (segments[digit][0])
    {
        glUniform4f(colorLocation, 0.0f, 0.0f, 0.0f, 1.0f);  // Crna kontura
        drawSegment(shaderProgram, centerX, centerY + size * 0.3f, segW, outlineThick);
        glUniform4f(colorLocation, 1.0f, 1.0f, 1.0f, 1.0f);  // Beli segment
        drawSegment(shaderProgram, centerX, centerY + size * 0.3f, segW, segThick);
    }
    // Segment 1: gornji desni vertikalni
    if (segments[digit][1])
    {
        glUniform4f(colorLocation, 0.0f, 0.0f, 0.0f, 1.0f);
        drawSegment(shaderProgram, centerX + size * 0.15f, centerY + size * 0.15f, outlineThick, segH);
        glUniform4f(colorLocation, 1.0f, 1.0f, 1.0f, 1.0f);
        drawSegment(shaderProgram, centerX + size * 0.15f, centerY + size * 0.15f, segThick, segH);
    }
    // Segment 2: donji desni vertikalni
    if (segments[digit][2])
    {
        glUniform4f(colorLocation, 0.0f, 0.0f, 0.0f, 1.0f);
        drawSegment(shaderProgram, centerX + size * 0.15f, centerY - size * 0.15f, outlineThick, segH);
        glUniform4f(colorLocation, 1.0f, 1.0f, 1.0f, 1.0f);
        drawSegment(shaderProgram, centerX + size * 0.15f, centerY - size * 0.15f, segThick, segH);
    }
    // Segment 3: donji horizontalni
    if (segments[digit][3])
    {
        glUniform4f(colorLocation, 0.0f, 0.0f, 0.0f, 1.0f);
        drawSegment(shaderProgram, centerX, centerY - size * 0.3f, segW, outlineThick);
        glUniform4f(colorLocation, 1.0f, 1.0f, 1.0f, 1.0f);
        drawSegment(shaderProgram, centerX, centerY - size * 0.3f, segW, segThick);
    }
    // Segment 4: donji levi vertikalni
    if (segments[digit][4])
    {
        glUniform4f(colorLocation, 0.0f, 0.0f, 0.0f, 1.0f);
        drawSegment(shaderProgram, centerX - size * 0.15f, centerY - size * 0.15f, outlineThick, segH);
        glUniform4f(colorLocation, 1.0f, 1.0f, 1.0f, 1.0f);
        drawSegment(shaderProgram, centerX - size * 0.15f, centerY - size * 0.15f, segThick, segH);
    }
    // Segment 5: gornji levi vertikalni
    if (segments[digit][5])
    {
        glUniform4f(colorLocation, 0.0f, 0.0f, 0.0f, 1.0f);
        drawSegment(shaderProgram, centerX - size * 0.15f, centerY + size * 0.15f, outlineThick, segH);
        glUniform4f(colorLocation, 1.0f, 1.0f, 1.0f, 1.0f);
        drawSegment(shaderProgram, centerX - size * 0.15f, centerY + size * 0.15f, segThick, segH);
    }
    // Segment 6: srednji horizontalni
    if (segments[digit][6])
    {
        glUniform4f(colorLocation, 0.0f, 0.0f, 0.0f, 1.0f);
        drawSegment(shaderProgram, centerX, centerY, segW, outlineThick);
        glUniform4f(colorLocation, 1.0f, 1.0f, 1.0f, 1.0f);
        drawSegment(shaderProgram, centerX, centerY, segW, segThick);
    }
}

// ===============================
// FUNKCIJA: CRTAANJE IKONE VATRE
// ===============================
// Renderuje ikonu vatre (narandžasta) koja se prikazuje kada klima greje (measured < desired)
// Sastoji se od 2 trougla koji simuliraju plamen
void drawFireIcon(GLuint shaderProgram, float x, float y, float size)
{
    // Postavi narandžastu boju (crvena + zelena = narandžasta)
    GLint colorLocation = glGetUniformLocation(shaderProgram, "uColor");
    glUniform4f(colorLocation, 1.0f, 0.3f, 0.0f, 1.0f);
    
    // Prvi trougao (levi deo plamena)
    float vertices1[] = {
        x, y + size * 0.3f, 0.0f, 0.0f,              // Gornji vrh
        x + size * 0.2f, y - size * 0.2f, 1.0f, 0.0f,  // Desni donji ugao
        x - size * 0.15f, y - size * 0.1f, 0.0f, 1.0f  // Levi donji ugao
    };
    
    // Drugi trougao (desni deo plamena)
    float vertices2[] = {
        x + size * 0.1f, y + size * 0.2f, 0.0f, 0.0f,  // Gornji vrh
        x + size * 0.3f, y - size * 0.3f, 1.0f, 0.0f,  // Desni donji ugao
        x, y - size * 0.2f, 0.0f, 1.0f                 // Levi donji ugao
    };
    
    // Kreiraj privremeni VAO i VBO
    GLuint tempVAO, tempVBO;
    glGenVertexArrays(1, &tempVAO);
    glGenBuffers(1, &tempVBO);
    glBindVertexArray(tempVAO);
    glBindBuffer(GL_ARRAY_BUFFER, tempVBO);
    
    // Postavi uniforme: bez teksture, bez rotacije
    GLint useTextureLocation = glGetUniformLocation(shaderProgram, "uUseTexture");
    glUniform1i(useTextureLocation, 0);
    GLint rotationLocation = glGetUniformLocation(shaderProgram, "uRotation");
    glUniform1f(rotationLocation, 0.0f);
    GLint rotationCenterLocation = glGetUniformLocation(shaderProgram, "uRotationCenter");
    glUniform2f(rotationCenterLocation, 0.0f, 0.0f);
    
    // Konfiguriši vertex atribute i renderuj prvi trougao
    glBufferData(GL_ARRAY_BUFFER, sizeof(vertices1), vertices1, GL_STATIC_DRAW);
    glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, 4 * sizeof(float), (void*)0);
    glEnableVertexAttribArray(0);
    glVertexAttribPointer(1, 2, GL_FLOAT, GL_FALSE, 4 * sizeof(float), (void*)(2 * sizeof(float)));
    glEnableVertexAttribArray(1);
    glDrawArrays(GL_TRIANGLES, 0, 3);
    
    // Renderuj drugi trougao
    glBufferData(GL_ARRAY_BUFFER, sizeof(vertices2), vertices2, GL_STATIC_DRAW);
    glDrawArrays(GL_TRIANGLES, 0, 3);
    
    // Oslobodi privremene resurse
    glDeleteVertexArrays(1, &tempVAO);
    glDeleteBuffers(1, &tempVBO);
}

// ===============================
// FUNKCIJA: CRTAANJE IKONE PAHULJE
// ===============================
// Renderuje ikonu pahulje (svetlo plava) koja se prikazuje kada klima hladi (measured > desired)
// Sastoji se od 6 linija u X obliku (vertikalna, horizontalna, 4 dijagonalne)
void drawSnowIcon(GLuint shaderProgram, float x, float y, float size)
{
    // Postavi svetlo plavu boju
    GLint colorLocation = glGetUniformLocation(shaderProgram, "uColor");
    glUniform4f(colorLocation, 0.7f, 0.9f, 1.0f, 1.0f);
    
    // Postavi uniforme: bez teksture, bez rotacije
    GLint useTextureLocation = glGetUniformLocation(shaderProgram, "uUseTexture");
    glUniform1i(useTextureLocation, 0);
    GLint rotationLocation = glGetUniformLocation(shaderProgram, "uRotation");
    glUniform1f(rotationLocation, 0.0f);
    GLint rotationCenterLocation = glGetUniformLocation(shaderProgram, "uRotationCenter");
    glUniform2f(rotationCenterLocation, 0.0f, 0.0f);
    
    float lineThick = size * 0.02f;  // Debljina linija
    // Crtaj 6 linija koje formiraju pahulju:
    drawSegment(shaderProgram, x, y, lineThick, size * 0.4f);              // Vertikalna linija
    drawSegment(shaderProgram, x, y, size * 0.4f, lineThick);             // Horizontalna linija
    drawSegment(shaderProgram, x + size * 0.15f, y + size * 0.15f, lineThick, size * 0.25f);  // Dijagonala gore-desno
    drawSegment(shaderProgram, x - size * 0.15f, y - size * 0.15f, lineThick, size * 0.25f);  // Dijagonala dole-levo
    drawSegment(shaderProgram, x - size * 0.15f, y + size * 0.15f, lineThick, size * 0.25f);  // Dijagonala gore-levo
    drawSegment(shaderProgram, x + size * 0.15f, y - size * 0.15f, lineThick, size * 0.25f);  // Dijagonala dole-desno
}

// ===============================
// FUNKCIJA: CRTAANJE IKONE CHECK (✓)
// ===============================
// Renderuje zelenu check ikonu koja se prikazuje kada je temperatura postignuta (measured ≈ desired)
// Sastoji se od 2 segmenta koji formiraju check znak
void drawCheckIcon(GLuint shaderProgram, float x, float y, float size)
{
    // Postavi zelenu boju
    GLint colorLocation = glGetUniformLocation(shaderProgram, "uColor");
    glUniform4f(colorLocation, 0.0f, 1.0f, 0.0f, 1.0f);
    
    // Postavi uniforme: bez teksture, bez rotacije
    GLint useTextureLocation = glGetUniformLocation(shaderProgram, "uUseTexture");
    glUniform1i(useTextureLocation, 0);
    GLint rotationLocation = glGetUniformLocation(shaderProgram, "uRotation");
    glUniform1f(rotationLocation, 0.0f);
    GLint rotationCenterLocation = glGetUniformLocation(shaderProgram, "uRotationCenter");
    glUniform2f(rotationCenterLocation, 0.0f, 0.0f);
    
    float thick = size * 0.03f;  // Debljina linija
    // Crtaj 2 segmenta koji formiraju check znak:
    drawSegment(shaderProgram, x - size * 0.1f, y, thick, size * 0.15f);      // Vertikalna linija (leva strana)
    drawSegment(shaderProgram, x, y - size * 0.1f, size * 0.2f, thick);     // Horizontalna linija (donja strana)
}

// ===============================
// STRUKTURA: KRUG
// ===============================
// Struktura koja čuva OpenGL resurse za krug
struct Circle {
    GLuint VAO;         // Vertex Array Object
    GLuint VBO;         // Vertex Buffer Object
    int vertexCount;    // Broj vertexa (segments + 2: centar + obim)
};

// ===============================
// FUNKCIJA: KREIRANJE KRUGA
// ===============================
// Kreira krug sa centrom u (centerX, centerY) i poluprečnikom radius
// Koristi TRIANGLE_FAN za renderovanje (centar + tačke na obimu)
// segments određuje broj tačaka na obimu (više = glatkiji krug)
Circle createCircle(float centerX, float centerY, float radius, int segments)
{
    Circle circle;
    circle.vertexCount = segments + 2;  // Centar + (segments + 1) tačaka na obimu

    // Alociraj memoriju za vertexe: [x, y] za svaki vertex
    float* vertices = new float[(segments + 2) * 2];
    
    // Prvi vertex je centar kruga
    vertices[0] = centerX;
    vertices[1] = centerY;

    // Generiši tačke na obimu kruga
    for (int i = 0; i <= segments; i++)
    {
        float angle = 2.0f * 3.14159265359f * i / segments;  // Ugao u radijanima
        vertices[(i + 1) * 2] = centerX + radius * cosf(angle);      // X koordinata
        vertices[(i + 1) * 2 + 1] = centerY + radius * sinf(angle);  // Y koordinata
    }

    // Generiši VAO i VBO
    glGenVertexArrays(1, &circle.VAO);
    glGenBuffers(1, &circle.VBO);

    // Konfiguriši VAO
    glBindVertexArray(circle.VAO);
    glBindBuffer(GL_ARRAY_BUFFER, circle.VBO);
    glBufferData(GL_ARRAY_BUFFER, sizeof(float) * (segments + 2) * 2, vertices, GL_STATIC_DRAW);

    // Konfiguriši vertex atribut 0 (samo pozicija, bez teksturnih koordinata)
    glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, 2 * sizeof(float), (void*)0);
    glEnableVertexAttribArray(0);

    // Odveži buffer i VAO
    glBindBuffer(GL_ARRAY_BUFFER, 0);
    glBindVertexArray(0);

    // Oslobodi memoriju
    delete[] vertices;

    return circle;  // Vrati strukturu sa VAO/VBO ID-evima
}

// ===============================
// FUNKCIJA: CRTAANJE KRUGA
// ===============================
// Renderuje krug sa solid bojom
// centerX i centerY se koriste kao centar rotacije (ako je potrebna rotacija)
void drawCircle(GLuint shaderProgram, const Circle& circle, float r, float g, float b, float a, float centerX = 0.0f, float centerY = 0.0f)
{
    // Postavi uniformu za boju
    GLint colorLocation = glGetUniformLocation(shaderProgram, "uColor");
    glUniform4f(colorLocation, r, g, b, a);

    // Postavi centar rotacije (koristi se ako je potrebna rotacija)
    GLint rotationCenterLocation = glGetUniformLocation(shaderProgram, "uRotationCenter");
    glUniform2f(rotationCenterLocation, centerX, centerY);

    // Renderuj krug koristeći TRIANGLE_FAN (centar + tačke na obimu)
    glBindVertexArray(circle.VAO);
    glDrawArrays(GL_TRIANGLE_FAN, 0, circle.vertexCount);
    glBindVertexArray(0);
}

// ===============================
// STRUKTURA: LINIJE VENTILATORA
// ===============================
// Struktura koja čuva OpenGL resurse za linije ventilatora
struct FanLines {
    GLuint VAO;      // Vertex Array Object
    GLuint VBO;      // Vertex Buffer Object
    int lineCount;   // Broj linija (svaka linija = 2 vertexa)
};

// ===============================
// FUNKCIJA: KREIRANJE LINIJA VENTILATORA
// ===============================
// Kreira linije koje se rotiraju sa ventilatorom
// Svaka linija ide od centra do tačke na obimu kruga
// Format vertexa: [x1, y1, x2, y2] za svaku liniju
FanLines createFanLines(float centerX, float centerY, float radius, int numLines)
{
    FanLines lines;
    lines.lineCount = numLines;  // Broj linija

    // Alociraj memoriju: svaka linija = 2 vertexa, svaki vertex = [x, y]
    float* vertices = new float[numLines * 4];

    // Generiši linije koje idu od centra do tačaka na obimu
    for (int i = 0; i < numLines; i++)
    {
        float angle = 2.0f * 3.14159265359f * i / numLines;  // Ugao u radijanima
        vertices[i * 4] = centerX;                           // Početak linije (centar)
        vertices[i * 4 + 1] = centerY;
        vertices[i * 4 + 2] = centerX + radius * cosf(angle);  // Kraj linije (na obimu)
        vertices[i * 4 + 3] = centerY + radius * sinf(angle);
    }

    // Generiši VAO i VBO
    glGenVertexArrays(1, &lines.VAO);
    glGenBuffers(1, &lines.VBO);

    // Konfiguriši VAO
    glBindVertexArray(lines.VAO);
    glBindBuffer(GL_ARRAY_BUFFER, lines.VBO);
    glBufferData(GL_ARRAY_BUFFER, sizeof(float) * numLines * 4, vertices, GL_STATIC_DRAW);

    // Konfiguriši vertex atribut 0 (samo pozicija)
    glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, 2 * sizeof(float), (void*)0);
    glEnableVertexAttribArray(0);

    // Odveži buffer i VAO
    glBindBuffer(GL_ARRAY_BUFFER, 0);
    glBindVertexArray(0);

    // Oslobodi memoriju
    delete[] vertices;

    return lines;  // Vrati strukturu sa VAO/VBO ID-evima
}

// ===============================
// FUNKCIJA: CRTAANJE LINIJA VENTILATORA
// ===============================
// Renderuje linije ventilatora
// centerX i centerY se koriste kao centar rotacije (rotacija se primenjuje u main loop-u)
void drawFanLines(GLuint shaderProgram, const FanLines& lines, float r, float g, float b, float a, float centerX = 0.0f, float centerY = 0.0f)
{
    // Postavi uniformu za boju
    GLint colorLocation = glGetUniformLocation(shaderProgram, "uColor");
    glUniform4f(colorLocation, r, g, b, a);

    // Postavi centar rotacije
    GLint rotationCenterLocation = glGetUniformLocation(shaderProgram, "uRotationCenter");
    glUniform2f(rotationCenterLocation, centerX, centerY);

    // Renderuj linije (GL_LINES: svaka 2 vertexa = 1 linija)
    glBindVertexArray(lines.VAO);
    glDrawArrays(GL_LINES, 0, lines.lineCount * 2);  // lineCount * 2 jer svaka linija ima 2 vertexa
    glBindVertexArray(0);
}

// ===============================
// CALLBACK FUNKCIJA: PROMENA VELIČINE PROZORA
// ===============================
// Poziva se kada korisnik menja veličinu prozora
// Ažurira OpenGL viewport da odgovara novoj veličini
void framebuffer_size_callback(GLFWwindow* window, int width, int height)
{
    glViewport(0, 0, width, height);  // Postavi viewport na celu površinu prozora
}

// ===============================
// FUNKCIJA: OBRADA UNOSA SA TASTATURE
// ===============================
// Proverava stanje tastera i ažurira odgovarajuće promenljive
// - ESCAPE: zatvara prozor
// - SPACE: prazni lavor
// - S: aktivira sleep mod (samo ako je klima uključena)
// - UP: povećava željenu temperaturu (max 30°C)
// - DOWN: smanjuje željenu temperaturu (min 18°C)
void processInput(GLFWwindow* window, float& targetTemperature, bool& sleepMode, double& sleepStartTime, bool& isOn, bool& upKeyPressed, bool& downKeyPressed)
{
    // ESCAPE: zatvori prozor
    if (glfwGetKey(window, GLFW_KEY_ESCAPE) == GLFW_PRESS)
        glfwSetWindowShouldClose(window, true);
    
    // SPACE: prazni lavor (resetuje basinFill i basinFull)
    if (glfwGetKey(window, GLFW_KEY_SPACE) == GLFW_PRESS)
    {
        basinFill = 0.0f;
        basinFull = false;
    }
    
    // S: aktivira sleep mod (samo ako je klima uključena i nije već u sleep modu)
    if (glfwGetKey(window, GLFW_KEY_S) == GLFW_PRESS && isOn && !sleepMode)
    {
        sleepMode = true;
        sleepStartTime = glfwGetTime();  // Zabeleži vreme aktivacije sleep moda
    }
    
    // UP: povećaj željenu temperaturu (sa debouncing-om)
    if (glfwGetKey(window, GLFW_KEY_UP) == GLFW_PRESS && !upKeyPressed)
    {
        upKeyPressed = true;  // Postavi flag da je taster pritisnut
        targetTemperature += 1.0f;  // Povećaj za 1°C
        if (targetTemperature > 30.0f)  // Ograniči na maksimum
            targetTemperature = 30.0f;
    }
    else if (glfwGetKey(window, GLFW_KEY_UP) == GLFW_RELEASE)
    {
        upKeyPressed = false;  // Resetuj flag kada se taster otpusti
    }
    
    // DOWN: smanji željenu temperaturu (sa debouncing-om)
    if (glfwGetKey(window, GLFW_KEY_DOWN) == GLFW_PRESS && !downKeyPressed)
    {
        downKeyPressed = true;  // Postavi flag da je taster pritisnut
        targetTemperature -= 1.0f;  // Smanji za 1°C
        if (targetTemperature < 18.0f)  // Ograniči na minimum
            targetTemperature = 18.0f;
    }
    else if (glfwGetKey(window, GLFW_KEY_DOWN) == GLFW_RELEASE)
    {
        downKeyPressed = false;  // Resetuj flag kada se taster otpusti
    }
}

// ===============================
// FUNKCIJA: AŽURIRANJE TEMPERATURE
// ===============================
// Ažurira izmerenu temperaturu u odnosu na željenu temperaturu i stanje klime
// - Sleep mod: postavlja target na 25°C i greje do te vrednosti
// - Klima uključena: hlađi/greje prema targetTemperature (brzina 0.5°C/s)
// - Klima isključena: temperatura se vraća na 25°C (brzina 0.5°C/s)
void updateTemperature(float& temperature, float& targetTemperature, bool isOn, bool sleepMode, double currentTime, double sleepStartTime, float deltaTime)
{
    // Sleep mod: postavi target na 25°C i greji do te vrednosti
    if (sleepMode && isOn)
    {
        double sleepElapsed = currentTime - sleepStartTime;
        if (sleepElapsed >= 10.0)  // Ako je prošlo 10 sekundi, ne radi ništa (klima će se isključiti)
        {
            return;
        }
        else
        {
            targetTemperature = 25.0f;  // Postavi target na 25°C
            if (temperature < 25.0f)   // Ako je temperatura niža, greji
            {
                temperature += 0.3f * deltaTime;  // Brzina grejanja: 0.3°C/s
                if (temperature > 25.0f)
                    temperature = 25.0f;  // Ograniči na 25°C
            }
        }
    }
    // Klima uključena: hlađi ili greji prema targetTemperature
    else if (isOn)
    {
        if (temperature > targetTemperature)  // Ako je toplije od željene, hladi
        {
            temperature -= 0.5f * deltaTime;  // Brzina hlađenja: 0.5°C/s
            if (temperature < targetTemperature)
                temperature = targetTemperature;  // Ne pređi target
        }
        else if (temperature < targetTemperature)  // Ako je hladnije od željene, greji
        {
            temperature += 0.5f * deltaTime;  // Brzina grejanja: 0.5°C/s
            if (temperature > targetTemperature)
                temperature = targetTemperature;  // Ne pređi target
        }
        
        // Ograniči minimum na 18°C
        if (temperature < 18.0f)
            temperature = 18.0f;
    }
    // Klima isključena: temperatura se vraća na 25°C (sobna temperatura)
    else
    {
        temperature += 0.5f * deltaTime;  // Brzina vraćanja: 0.5°C/s
        if (temperature > 25.0f)
            temperature = 25.0f;  // Ograniči na 25°C
    }
}

// ===============================
// FUNKCIJA: IZRAČUNAVANJE BOJE TELA KLIME
// ===============================
// Izračunava boju tela klime na osnovu temperature
// Hladnija temperatura = plavija boja, toplija = crvenija
// Vraća normalizovanu vrednost t (0.0 = 18°C, 1.0 = 25°C)
float calculateBodyColor(float temperature, float& r, float& g, float& b)
{
    // Normalizuj temperaturu na opseg [0, 1] gde 0 = 18°C, 1 = 25°C
    float t = (temperature - 18.0f) / (25.0f - 18.0f);
    if (t < 0.0f) t = 0.0f;  // Ograniči minimum
    if (t > 1.0f) t = 1.0f;  // Ograniči maksimum
    
    // Interpoliraj boju: hladno (t=0) = plavo, toplo (t=1) = crveno
    r = 0.8f + t * 0.2f;   // Crvena: 0.8 → 1.0
    g = 0.85f + t * 0.15f; // Zelena: 0.85 → 1.0
    b = 0.95f + t * 0.05f; // Plava: 0.95 → 1.0
    
    return t;  // Vrati normalizovanu vrednost
}

// ===============================
// FUNKCIJA: IZRAČUNAVANJE BRZINE ROTACIJE VENTILATORA
// ===============================
// Izračunava brzinu rotacije ventilatora u radijanima po sekundi
// - Normalan mod: brzina proporcionalna razlici temperature (hladnije = brže)
// - Sleep mod: brzina se smanjuje linearno tokom 10 sekundi do 0
// - Klima isključena: brzina = 0
float calculateRotationSpeed(bool isOn, bool sleepMode, float temperature, double currentTime, double sleepStartTime)
{
    // Normalan mod: brzina proporcionalna razlici temperature
    if (isOn && !sleepMode)
    {
        // Formula: (30 - temp) / 12 * 5
        // Hladnije = veća razlika = brža rotacija
        float speed = (30.0f - temperature) / 12.0f * 5.0f;
        if (speed < 1.0f) speed = 1.0f;  // Minimum: 1 rad/s
        if (speed > 5.0f) speed = 5.0f;  // Maksimum: 5 rad/s
        return speed;
    }
    // Sleep mod: brzina se smanjuje tokom 10 sekundi
    else if (isOn && sleepMode)
    {
        double sleepElapsed = currentTime - sleepStartTime;  // Vreme od aktivacije sleep moda
        float sleepProgress = (float)(sleepElapsed / 10.0);   // Progress: 0.0 → 1.0 (10 sekundi)
        if (sleepProgress > 1.0f) sleepProgress = 1.0f;
        
        // Izračunaj baznu brzinu (kao u normalnom modu)
        float baseSpeed = (30.0f - temperature) / 12.0f * 5.0f;
        if (baseSpeed < 1.0f) baseSpeed = 1.0f;
        if (baseSpeed > 5.0f) baseSpeed = 5.0f;
        
        // Smanji brzinu linearno: baseSpeed * (1 - progress)
        return baseSpeed * (1.0f - sleepProgress);
    }
    // Klima isključena: ventilator ne rotira
    return 0.0f;
}

// ===============================
// FUNKCIJA: INICIJALIZACIJA PROZORA
// ===============================
// Inicijalizuje GLFW, kreira fullscreen prozor, učitava GLAD i postavlja viewport
// Vraća pointer na GLFWwindow ili NULL ako dođe do greške
GLFWwindow* initializeWindow()
{
    // Inicijalizuj GLFW
    glfwInit();
    
    // Postavi OpenGL verziju na 3.3
    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);  // Core profile (bez legacy funkcija)

#ifdef __APPLE__
    // Na macOS je potrebno uključiti forward compatibility
    glfwWindowHint(GLFW_OPENGL_FORWARD_COMPAT, GL_TRUE);
#endif

    // Uzmi primarni monitor i njegov video mod (rezolucija)
    GLFWmonitor* monitor = glfwGetPrimaryMonitor();
    const GLFWvidmode* mode = glfwGetVideoMode(monitor);
    
    // Kreiraj fullscreen prozor
    GLFWwindow* window = glfwCreateWindow(mode->width, mode->height, "OpenGL 3.3 Starter", monitor, NULL);
    if (window == NULL)
    {
        std::cout << "Greška: Neuspešno kreiranje GLFW prozora" << std::endl;
        glfwTerminate();
        return NULL;
    }
    
    // Postavi prozor kao trenutni OpenGL kontekst
    glfwMakeContextCurrent(window);
    
    // Registruj callback za promenu veličine prozora
    glfwSetFramebufferSizeCallback(window, framebuffer_size_callback);

    // Učitaj OpenGL funkcije preko GLAD
    if (!gladLoadGLLoader((GLADloadproc)glfwGetProcAddress))
    {
        std::cout << "Greška: Neuspešna inicijalizacija GLAD" << std::endl;
        return NULL;
    }

    // Postavi viewport na celu površinu prozora
    glViewport(0, 0, mode->width, mode->height);
    return window;  // Vrati pointer na prozor
}

// ===============================
// GLAVNA FUNKCIJA: MAIN
// ===============================
// Inicijalizuje aplikaciju, učitava resurse, pokreće glavnu petlju i oslobađa resurse
int main()
{
    // ===============================
    // INICIJALIZACIJA PROZORA
    // ===============================
    GLFWwindow* window = initializeWindow();  // Kreiraj fullscreen prozor i učitaj GLAD
    if (window == NULL)
        return -1;  // Ako inicijalizacija ne uspe, izađi

    // ===============================
    // UČITAVANJE OPENGL FUNKCIJA
    // ===============================
    // Učitaj OpenGL funkcije koje nisu dostupne kroz GLAD dinamički
    glActiveTexture = (PFNGLACTIVETEXTUREPROC)glfwGetProcAddress("glActiveTexture");      // Aktivira teksturni slot
    glBindTexture = (PFNGLBINDTEXTUREPROC)glfwGetProcAddress("glBindTexture");          // Veže teksturu
    glGenTextures = (PFNGLGENTEXTURESPROC)glfwGetProcAddress("glGenTextures");         // Generiše teksturne ID-eve
    glTexImage2D = (PFNGLTEXIMAGE2DPROC)glfwGetProcAddress("glTexImage2D");            // Učitava podatke u teksturu
    glTexParameteri = (PFNGLTEXPARAMETERIPROC)glfwGetProcAddress("glTexParameteri");    // Postavlja parametre teksture
    glDeleteTextures = (PFNGLDELETETEXTURESPROC)glfwGetProcAddress("glDeleteTextures"); // Briše teksture
    glEnable = (PFNGLENABLEPROC)glfwGetProcAddress("glEnable");                       // Uključuje OpenGL capability
    glDisable = (PFNGLDISABLEPROC)glfwGetProcAddress("glDisable");                     // Isključuje OpenGL capability
    glBlendFunc = (PFNGLBLENDFUNCPROC)glfwGetProcAddress("glBlendFunc");              // Postavlja blend funkciju

    // ===============================
    // UČITAVANJE KURSORA
    // ===============================
    int width, height;
    glfwGetFramebufferSize(window, &width, &height);  // Uzmi dimenzije framebuffer-a

    // Učitaj sliku za kursor (remote kontroler)
    GLFWimage cursorImage;
    int cursorWidth, cursorHeight, channels;
    unsigned char* cursorData = stbi_load("../assets/remote.png", &cursorWidth, &cursorHeight, &channels, 4);
    if (!cursorData)  // Ako ne uspe iz parent direktorijuma, probaj iz trenutnog
    {
        cursorData = stbi_load("assets/remote.png", &cursorWidth, &cursorHeight, &channels, 4);
    }
    if (cursorData)
    {
        std::cout << "Cursor slika učitana: " << cursorWidth << "x" << cursorHeight << std::endl;
        cursorImage.width = cursorWidth;
        cursorImage.height = cursorHeight;
        cursorImage.pixels = cursorData;
        GLFWcursor* cursor = glfwCreateCursor(&cursorImage, 0, 0);  // Kreiraj kursor
        if (cursor)
        {
            glfwSetCursor(window, cursor);  // Postavi kursor na prozor
            std::cout << "Cursor postavljen uspešno" << std::endl;
        }
        else
        {
            std::cout << "Greška: Neuspešno kreiranje kursora" << std::endl;
        }
        stbi_image_free(cursorData);  // Oslobodi memoriju
    }
    else
    {
        std::cout << "Greška: Neuspešno učitavanje assets/remote.png" << std::endl;
    }

    // Registruj callback za klik miša
    glfwSetMouseButtonCallback(window, mouseButtonCallback);

    // ===============================
    // KREIRANJE SHADER PROGRAMA
    // ===============================
    GLuint shaderProgram = createShaderProgram();  // Kompajliraj i linkuj shader program

    // ===============================
    // UČITAVANJE TEKSTURA
    // ===============================
    // Učitaj teksturu sa ciframa (0-9 u jednom horizontalnom redu)
    int digitsWidth, digitsHeight, digitsChannels;
    unsigned char* digitsData = stbi_load("../assets/digits.png", &digitsWidth, &digitsHeight, &digitsChannels, 4);
    if (!digitsData)
        digitsData = stbi_load("assets/digits.png", &digitsWidth, &digitsHeight, &digitsChannels, 4);
    
    GLuint digitsTexture = 0;
    if (digitsData)
    {
        glGenTextures(1, &digitsTexture);  // Generiši teksturni ID
        glBindTexture(GL_TEXTURE_2D, digitsTexture);  // Aktiviraj teksturu
        glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, digitsWidth, digitsHeight, 0, GL_RGBA, GL_UNSIGNED_BYTE, digitsData);  // Učitaj podatke
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);  // Nearest filtering (bez interpolacije)
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
        stbi_image_free(digitsData);  // Oslobodi memoriju
    }

    int fireWidth, fireHeight, fireChannels;
    unsigned char* fireData = stbi_load("../assets/fire.png", &fireWidth, &fireHeight, &fireChannels, 4);
    if (!fireData)
        fireData = stbi_load("assets/fire.png", &fireWidth, &fireHeight, &fireChannels, 4);
    
    GLuint fireTexture = 0;
    if (fireData)
    {
        glGenTextures(1, &fireTexture);
        glBindTexture(GL_TEXTURE_2D, fireTexture);
        glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, fireWidth, fireHeight, 0, GL_RGBA, GL_UNSIGNED_BYTE, fireData);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
        stbi_image_free(fireData);
    }

    int snowWidth, snowHeight, snowChannels;
    unsigned char* snowData = stbi_load("../assets/snow.png", &snowWidth, &snowHeight, &snowChannels, 4);
    if (!snowData)
        snowData = stbi_load("assets/snow.png", &snowWidth, &snowHeight, &snowChannels, 4);
    
    GLuint snowTexture = 0;
    if (snowData)
    {
        glGenTextures(1, &snowTexture);
        glBindTexture(GL_TEXTURE_2D, snowTexture);
        glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, snowWidth, snowHeight, 0, GL_RGBA, GL_UNSIGNED_BYTE, snowData);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
        stbi_image_free(snowData);
    }

    int checkWidth, checkHeight, checkChannels;
    unsigned char* checkData = stbi_load("../assets/check.png", &checkWidth, &checkHeight, &checkChannels, 4);
    if (!checkData)
        checkData = stbi_load("assets/check.png", &checkWidth, &checkHeight, &checkChannels, 4);
    
    GLuint checkTexture = 0;
    if (checkData)
    {
        glGenTextures(1, &checkTexture);
        glBindTexture(GL_TEXTURE_2D, checkTexture);
        glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, checkWidth, checkHeight, 0, GL_RGBA, GL_UNSIGNED_BYTE, checkData);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
        stbi_image_free(checkData);
    }

    // ===============================
    // GENERISANJE STUDENTSKE TEKSTURE
    // ===============================
    // Kreiraj procedurnu teksturu sa imenom i indeksom studenta
    int studentInfoWidth = 256;   // Širina teksture u pikselima
    int studentInfoHeight = 64;   // Visina teksture u pikselima
    unsigned char* studentInfoData = new unsigned char[studentInfoWidth * studentInfoHeight * 4];  // RGBA podaci
    
    // Inicijalizuj sve piksele na crnu boju sa alpha = 180 (semi-transparentan)
    for (int i = 0; i < studentInfoWidth * studentInfoHeight; i++)
    {
        studentInfoData[i * 4 + 0] = 0;    // R = 0
        studentInfoData[i * 4 + 1] = 0;    // G = 0
        studentInfoData[i * 4 + 2] = 0;    // B = 0
        studentInfoData[i * 4 + 3] = 180;  // A = 180 (semi-transparentan)
    }
    
    
    // Definiši bitmap font (8x8 piksela po karakteru)
    // Svaki karakter je predstavljen sa 8 bajtova, gde svaki bajt predstavlja jedan red
    unsigned char font8x8[128][8] = {0};
    font8x8['A'][0] = 0x3C; font8x8['A'][1] = 0x66; font8x8['A'][2] = 0x66; font8x8['A'][3] = 0x7E; font8x8['A'][4] = 0x66; font8x8['A'][5] = 0x66; font8x8['A'][6] = 0x66; font8x8['A'][7] = 0x00;
    font8x8['B'][0] = 0x7C; font8x8['B'][1] = 0x66; font8x8['B'][2] = 0x66; font8x8['B'][3] = 0x7C; font8x8['B'][4] = 0x66; font8x8['B'][5] = 0x66; font8x8['B'][6] = 0x7C; font8x8['B'][7] = 0x00;
    font8x8['C'][0] = 0x3C; font8x8['C'][1] = 0x66; font8x8['C'][2] = 0x60; font8x8['C'][3] = 0x60; font8x8['C'][4] = 0x60; font8x8['C'][5] = 0x66; font8x8['C'][6] = 0x3C; font8x8['C'][7] = 0x00;
    font8x8['D'][0] = 0x78; font8x8['D'][1] = 0x6C; font8x8['D'][2] = 0x66; font8x8['D'][3] = 0x66; font8x8['D'][4] = 0x66; font8x8['D'][5] = 0x6C; font8x8['D'][6] = 0x78; font8x8['D'][7] = 0x00;
    font8x8['E'][0] = 0x7E; font8x8['E'][1] = 0x60; font8x8['E'][2] = 0x60; font8x8['E'][3] = 0x7C; font8x8['E'][4] = 0x60; font8x8['E'][5] = 0x60; font8x8['E'][6] = 0x7E; font8x8['E'][7] = 0x00;
    font8x8['F'][0] = 0x7E; font8x8['F'][1] = 0x60; font8x8['F'][2] = 0x60; font8x8['F'][3] = 0x7C; font8x8['F'][4] = 0x60; font8x8['F'][5] = 0x60; font8x8['F'][6] = 0x60; font8x8['F'][7] = 0x00;
    font8x8['G'][0] = 0x3C; font8x8['G'][1] = 0x66; font8x8['G'][2] = 0x60; font8x8['G'][3] = 0x6E; font8x8['G'][4] = 0x66; font8x8['G'][5] = 0x66; font8x8['G'][6] = 0x3C; font8x8['G'][7] = 0x00;
    font8x8['H'][0] = 0x66; font8x8['H'][1] = 0x66; font8x8['H'][2] = 0x66; font8x8['H'][3] = 0x7E; font8x8['H'][4] = 0x66; font8x8['H'][5] = 0x66; font8x8['H'][6] = 0x66; font8x8['H'][7] = 0x00;
    font8x8['I'][0] = 0x3C; font8x8['I'][1] = 0x18; font8x8['I'][2] = 0x18; font8x8['I'][3] = 0x18; font8x8['I'][4] = 0x18; font8x8['I'][5] = 0x18; font8x8['I'][6] = 0x3C; font8x8['I'][7] = 0x00;
    font8x8['J'][0] = 0x1E; font8x8['J'][1] = 0x0C; font8x8['J'][2] = 0x0C; font8x8['J'][3] = 0x0C; font8x8['J'][4] = 0x6C; font8x8['J'][5] = 0x6C; font8x8['J'][6] = 0x38; font8x8['J'][7] = 0x00;
    font8x8['K'][0] = 0x66; font8x8['K'][1] = 0x6C; font8x8['K'][2] = 0x78; font8x8['K'][3] = 0x70; font8x8['K'][4] = 0x78; font8x8['K'][5] = 0x6C; font8x8['K'][6] = 0x66; font8x8['K'][7] = 0x00;
    font8x8['L'][0] = 0x60; font8x8['L'][1] = 0x60; font8x8['L'][2] = 0x60; font8x8['L'][3] = 0x60; font8x8['L'][4] = 0x60; font8x8['L'][5] = 0x60; font8x8['L'][6] = 0x7E; font8x8['L'][7] = 0x00;
    font8x8['M'][0] = 0x63; font8x8['M'][1] = 0x77; font8x8['M'][2] = 0x7F; font8x8['M'][3] = 0x6B; font8x8['M'][4] = 0x63; font8x8['M'][5] = 0x63; font8x8['M'][6] = 0x63; font8x8['M'][7] = 0x00;
    font8x8['N'][0] = 0x66; font8x8['N'][1] = 0x76; font8x8['N'][2] = 0x7E; font8x8['N'][3] = 0x7E; font8x8['N'][4] = 0x6E; font8x8['N'][5] = 0x66; font8x8['N'][6] = 0x66; font8x8['N'][7] = 0x00;
    font8x8['O'][0] = 0x3C; font8x8['O'][1] = 0x66; font8x8['O'][2] = 0x66; font8x8['O'][3] = 0x66; font8x8['O'][4] = 0x66; font8x8['O'][5] = 0x66; font8x8['O'][6] = 0x3C; font8x8['O'][7] = 0x00;
    font8x8['P'][0] = 0x7C; font8x8['P'][1] = 0x66; font8x8['P'][2] = 0x66; font8x8['P'][3] = 0x7C; font8x8['P'][4] = 0x60; font8x8['P'][5] = 0x60; font8x8['P'][6] = 0x60; font8x8['P'][7] = 0x00;
    font8x8['Q'][0] = 0x3C; font8x8['Q'][1] = 0x66; font8x8['Q'][2] = 0x66; font8x8['Q'][3] = 0x66; font8x8['Q'][4] = 0x6E; font8x8['Q'][5] = 0x6C; font8x8['Q'][6] = 0x3A; font8x8['Q'][7] = 0x00;
    font8x8['R'][0] = 0x7C; font8x8['R'][1] = 0x66; font8x8['R'][2] = 0x66; font8x8['R'][3] = 0x7C; font8x8['R'][4] = 0x78; font8x8['R'][5] = 0x6C; font8x8['R'][6] = 0x66; font8x8['R'][7] = 0x00;
    font8x8['S'][0] = 0x3C; font8x8['S'][1] = 0x66; font8x8['S'][2] = 0x60; font8x8['S'][3] = 0x3C; font8x8['S'][4] = 0x06; font8x8['S'][5] = 0x66; font8x8['S'][6] = 0x3C; font8x8['S'][7] = 0x00;
    font8x8['T'][0] = 0x7E; font8x8['T'][1] = 0x18; font8x8['T'][2] = 0x18; font8x8['T'][3] = 0x18; font8x8['T'][4] = 0x18; font8x8['T'][5] = 0x18; font8x8['T'][6] = 0x18; font8x8['T'][7] = 0x00;
    font8x8['U'][0] = 0x66; font8x8['U'][1] = 0x66; font8x8['U'][2] = 0x66; font8x8['U'][3] = 0x66; font8x8['U'][4] = 0x66; font8x8['U'][5] = 0x66; font8x8['U'][6] = 0x3C; font8x8['U'][7] = 0x00;
    font8x8['V'][0] = 0x66; font8x8['V'][1] = 0x66; font8x8['V'][2] = 0x66; font8x8['V'][3] = 0x66; font8x8['V'][4] = 0x66; font8x8['V'][5] = 0x3C; font8x8['V'][6] = 0x18; font8x8['V'][7] = 0x00;
    font8x8['W'][0] = 0x63; font8x8['W'][1] = 0x63; font8x8['W'][2] = 0x63; font8x8['W'][3] = 0x6B; font8x8['W'][4] = 0x7F; font8x8['W'][5] = 0x77; font8x8['W'][6] = 0x63; font8x8['W'][7] = 0x00;
    font8x8['X'][0] = 0x66; font8x8['X'][1] = 0x66; font8x8['X'][2] = 0x3C; font8x8['X'][3] = 0x18; font8x8['X'][4] = 0x3C; font8x8['X'][5] = 0x66; font8x8['X'][6] = 0x66; font8x8['X'][7] = 0x00;
    font8x8['Y'][0] = 0x66; font8x8['Y'][1] = 0x66; font8x8['Y'][2] = 0x66; font8x8['Y'][3] = 0x3C; font8x8['Y'][4] = 0x18; font8x8['Y'][5] = 0x18; font8x8['Y'][6] = 0x18; font8x8['Y'][7] = 0x00;
    font8x8['Z'][0] = 0x7E; font8x8['Z'][1] = 0x06; font8x8['Z'][2] = 0x0C; font8x8['Z'][3] = 0x18; font8x8['Z'][4] = 0x30; font8x8['Z'][5] = 0x60; font8x8['Z'][6] = 0x7E; font8x8['Z'][7] = 0x00;
    font8x8['a'][0] = 0x00; font8x8['a'][1] = 0x00; font8x8['a'][2] = 0x3C; font8x8['a'][3] = 0x06; font8x8['a'][4] = 0x3E; font8x8['a'][5] = 0x66; font8x8['a'][6] = 0x3E; font8x8['a'][7] = 0x00;
    font8x8['c'][0] = 0x00; font8x8['c'][1] = 0x00; font8x8['c'][2] = 0x3C; font8x8['c'][3] = 0x66; font8x8['c'][4] = 0x60; font8x8['c'][5] = 0x66; font8x8['c'][6] = 0x3C; font8x8['c'][7] = 0x00;
    font8x8['d'][0] = 0x06; font8x8['d'][1] = 0x06; font8x8['d'][2] = 0x3E; font8x8['d'][3] = 0x66; font8x8['d'][4] = 0x66; font8x8['d'][5] = 0x66; font8x8['d'][6] = 0x3E; font8x8['d'][7] = 0x00;
    font8x8['e'][0] = 0x00; font8x8['e'][1] = 0x00; font8x8['e'][2] = 0x3C; font8x8['e'][3] = 0x66; font8x8['e'][4] = 0x7E; font8x8['e'][5] = 0x60; font8x8['e'][6] = 0x3C; font8x8['e'][7] = 0x00;
    font8x8['i'][0] = 0x18; font8x8['i'][1] = 0x00; font8x8['i'][2] = 0x18; font8x8['i'][3] = 0x18; font8x8['i'][4] = 0x18; font8x8['i'][5] = 0x18; font8x8['i'][6] = 0x18; font8x8['i'][7] = 0x00;
    font8x8['j'][0] = 0x0C; font8x8['j'][1] = 0x00; font8x8['j'][2] = 0x0C; font8x8['j'][3] = 0x0C; font8x8['j'][4] = 0x6C; font8x8['j'][5] = 0x6C; font8x8['j'][6] = 0x38; font8x8['j'][7] = 0x00;
    font8x8['o'][0] = 0x00; font8x8['o'][1] = 0x00; font8x8['o'][2] = 0x3C; font8x8['o'][3] = 0x66; font8x8['o'][4] = 0x66; font8x8['o'][5] = 0x66; font8x8['o'][6] = 0x3C; font8x8['o'][7] = 0x00;
    font8x8['p'][0] = 0x00; font8x8['p'][1] = 0x00; font8x8['p'][2] = 0x7C; font8x8['p'][3] = 0x66; font8x8['p'][4] = 0x7C; font8x8['p'][5] = 0x60; font8x8['p'][6] = 0x60; font8x8['p'][7] = 0x00;
    font8x8['r'][0] = 0x00; font8x8['r'][1] = 0x00; font8x8['r'][2] = 0x7C; font8x8['r'][3] = 0x66; font8x8['r'][4] = 0x60; font8x8['r'][5] = 0x60; font8x8['r'][6] = 0x60; font8x8['r'][7] = 0x00;
    font8x8['0'][0] = 0x3C; font8x8['0'][1] = 0x66; font8x8['0'][2] = 0x6E; font8x8['0'][3] = 0x76; font8x8['0'][4] = 0x66; font8x8['0'][5] = 0x66; font8x8['0'][6] = 0x3C; font8x8['0'][7] = 0x00;
    font8x8['1'][0] = 0x18; font8x8['1'][1] = 0x38; font8x8['1'][2] = 0x18; font8x8['1'][3] = 0x18; font8x8['1'][4] = 0x18; font8x8['1'][5] = 0x18; font8x8['1'][6] = 0x3C; font8x8['1'][7] = 0x00;
    font8x8['2'][0] = 0x3C; font8x8['2'][1] = 0x66; font8x8['2'][2] = 0x06; font8x8['2'][3] = 0x0C; font8x8['2'][4] = 0x18; font8x8['2'][5] = 0x30; font8x8['2'][6] = 0x7E; font8x8['2'][7] = 0x00;
    font8x8['3'][0] = 0x3C; font8x8['3'][1] = 0x66; font8x8['3'][2] = 0x06; font8x8['3'][3] = 0x1C; font8x8['3'][4] = 0x06; font8x8['3'][5] = 0x66; font8x8['3'][6] = 0x3C; font8x8['3'][7] = 0x00;
    font8x8['4'][0] = 0x0C; font8x8['4'][1] = 0x1C; font8x8['4'][2] = 0x3C; font8x8['4'][3] = 0x6C; font8x8['4'][4] = 0x7E; font8x8['4'][5] = 0x0C; font8x8['4'][6] = 0x0C; font8x8['4'][7] = 0x00;
    font8x8['5'][0] = 0x7E; font8x8['5'][1] = 0x60; font8x8['5'][2] = 0x7C; font8x8['5'][3] = 0x06; font8x8['5'][4] = 0x06; font8x8['5'][5] = 0x66; font8x8['5'][6] = 0x3C; font8x8['5'][7] = 0x00;
    font8x8['6'][0] = 0x3C; font8x8['6'][1] = 0x66; font8x8['6'][2] = 0x60; font8x8['6'][3] = 0x7C; font8x8['6'][4] = 0x66; font8x8['6'][5] = 0x66; font8x8['6'][6] = 0x3C; font8x8['6'][7] = 0x00;
    font8x8['7'][0] = 0x7E; font8x8['7'][1] = 0x06; font8x8['7'][2] = 0x0C; font8x8['7'][3] = 0x18; font8x8['7'][4] = 0x30; font8x8['7'][5] = 0x30; font8x8['7'][6] = 0x30; font8x8['7'][7] = 0x00;
    font8x8['8'][0] = 0x3C; font8x8['8'][1] = 0x66; font8x8['8'][2] = 0x66; font8x8['8'][3] = 0x3C; font8x8['8'][4] = 0x66; font8x8['8'][5] = 0x66; font8x8['8'][6] = 0x3C; font8x8['8'][7] = 0x00;
    font8x8['9'][0] = 0x3C; font8x8['9'][1] = 0x66; font8x8['9'][2] = 0x66; font8x8['9'][3] = 0x3E; font8x8['9'][4] = 0x06; font8x8['9'][5] = 0x66; font8x8['9'][6] = 0x3C; font8x8['9'][7] = 0x00;
    font8x8['-'][0] = 0x00; font8x8['-'][1] = 0x00; font8x8['-'][2] = 0x00; font8x8['-'][3] = 0x7E; font8x8['-'][4] = 0x00; font8x8['-'][5] = 0x00; font8x8['-'][6] = 0x00; font8x8['-'][7] = 0x00;
    font8x8[' '][0] = 0x00; font8x8[' '][1] = 0x00; font8x8[' '][2] = 0x00; font8x8[' '][3] = 0x00; font8x8[' '][4] = 0x00; font8x8[' '][5] = 0x00; font8x8[' '][6] = 0x00; font8x8[' '][7] = 0x00;
    
    
    // Lambda funkcija za crtanje jednog karaktera na teksturi
    // c: karakter za crtanje, x, y: pozicija u teksturi
    auto drawChar = [&](char c, int x, int y) {
        if (c < 0 || c >= 128) return;  // Proveri validnost karaktera
        // Iteriraj kroz svaki piksel karaktera (8x8)
        for (int cy = 0; cy < 8; cy++)  // Red po red
        {
            for (int cx = 0; cx < 8; cx++)  // Kolona po kolona
            {
                // Proveri da li je bit postavljen (piksel treba da bude bel)
                if (font8x8[c][cy] & (1 << (7 - cx)))
                {
                    int px = x + cx;  // X pozicija piksela u teksturi
                    int py_flipped = studentInfoHeight - 1 - (y + cy);  // Y pozicija (flip-ovano jer OpenGL teksture imaju (0,0) dole-levo)
                    if (px >= 0 && px < studentInfoWidth && py_flipped >= 0 && py_flipped < studentInfoHeight)
                    {
                        int idx = (py_flipped * studentInfoWidth + px) * 4;  // Indeks u RGBA nizu
                        studentInfoData[idx + 0] = 255;  // R = bela
                        studentInfoData[idx + 1] = 255;  // G = bela
                        studentInfoData[idx + 2] = 255;  // B = bela
                        studentInfoData[idx + 3] = 255;  // A = neprovidna
                    }
                }
            }
        }
    };
    
    
    // Definiši tekst koji treba da se prikaže
    const char* line1 = "Andrej Popadic";  // Prva linija: ime
    const char* line2 = "RA-145-2021";    // Druga linija: indeks
    int startX = 8;                        // X offset za tekst
    int startY1 = studentInfoHeight - 20;  // Y pozicija prve linije (flip-ovano)
    int startY2 = studentInfoHeight - 48;  // Y pozicija druge linije (flip-ovano)
    int charWidth = 9;                     // Razmak između karaktera
    
    // Nacrtaj prvu liniju (ime)
    for (int i = 0; line1[i] != '\0'; i++)
    {
        char c = line1[i];
        if (c >= 'a' && c <= 'z') c = c - 'a' + 'A';  // Konvertuj u velika slova
        drawChar(c, startX + i * charWidth, startY1);
    }
    
    // Nacrtaj drugu liniju (indeks)
    for (int i = 0; line2[i] != '\0'; i++)
    {
        drawChar(line2[i], startX + i * charWidth, startY2);
    }
    
    // Kreiraj OpenGL teksturu od generisanih podataka
    GLuint studentInfoTexture = 0;
    glGenTextures(1, &studentInfoTexture);
    glBindTexture(GL_TEXTURE_2D, studentInfoTexture);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, studentInfoWidth, studentInfoHeight, 0, GL_RGBA, GL_UNSIGNED_BYTE, studentInfoData);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);  // Linear filtering za glatko skaliranje
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    delete[] studentInfoData;  // Oslobodi memoriju
    
    
    // ===============================
    // KREIRANJE GEOMETRIJE
    // ===============================
    // Kreiraj sve geometrijske objekte (VAO/VBO) za renderovanje
    Rectangle bodyRect = createRectangle(0.0f, 0.0f, 0.8f, 0.3f);              // Telo klime
    Rectangle ventRect = createRectangle(0.0f, -0.25f, 0.7f, 0.08f);            // Prečaga (flap) - pozicija se menja tokom animacije
    Circle fanCircle = createCircle(-0.3f, 0.0f, 0.08f, 32);                   // Krug ventilatora
    FanLines fanLines = createFanLines(-0.3f, 0.0f, 0.08f, 4);                // Linije ventilatora
    Rectangle studentInfoRect = createRectangle(-0.85f, -0.9f, 0.25f, 0.1f);     // Pravougaonik za studentsku teksturu
    Circle ledIndicator = createCircle(0.35f, 0.12f, 0.02f, 16);                // LED indikator (klikabilan)
    Rectangle basinRect = createRectangle(0.0f, -0.55f, 0.9f, 0.5f);           // Lavor
    Rectangle waterRect = createRectangle(0.0f, -0.8f, 0.9f, 0.0f);            // Voda (visina se menja)
    Rectangle screen1Rect = createRectangle(0.2f, 0.05f, 0.06f, 0.05f);        // Ekran 1: izmerena temperatura
    Rectangle screen2Rect = createRectangle(0.28f, 0.05f, 0.06f, 0.05f);       // Ekran 2: željena temperatura
    Rectangle screen3Rect = createRectangle(0.36f, 0.05f, 0.06f, 0.05f);       // Ekran 3: status ikona

    
    // ===============================
    // KREIRANJE UI VAO/VBO
    // ===============================
    // Kreiraj VAO/VBO za UI elemente (koristi se za dinamičko ažuriranje)
    GLuint uiVAO, uiVBO;
    glGenVertexArrays(1, &uiVAO);
    glGenBuffers(1, &uiVBO);
    glBindVertexArray(uiVAO);
    glBindBuffer(GL_ARRAY_BUFFER, uiVBO);
    glBufferData(GL_ARRAY_BUFFER, 16 * sizeof(float), nullptr, GL_DYNAMIC_DRAW);  // 4 vertexa * 4 float-a (x, y, u, v)
    glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, 4 * sizeof(float), (void*)0);
    glEnableVertexAttribArray(0);
    glVertexAttribPointer(1, 2, GL_FLOAT, GL_FALSE, 4 * sizeof(float), (void*)(2 * sizeof(float)));
    glEnableVertexAttribArray(1);
    glBindBuffer(GL_ARRAY_BUFFER, 0);
    glBindVertexArray(0);

    // ===============================
    // INICIJALIZACIJA STATE VARIJABLI
    // ===============================
    bool isOn = false;                    // Da li je klima uključena
    bool sleepMode = false;                // Da li je sleep mod aktivan
    float temperature = 25.0f;             // Trenutna izmerena temperatura (°C)
    float targetTemperature = 25.0f;      // Željena temperatura (°C)
    double lastTime = glfwGetTime();       // Vreme poslednjeg frame-a (za deltaTime)
    double sleepStartTime = 0.0;           // Vreme aktivacije sleep moda

    float ledPosX = 0.35f;                 // X pozicija LED indikatora u NDC
    float ledPosY = 0.12f;                 // Y pozicija LED indikatora u NDC
    float ledRadius = 0.02f;               // Poluprečnik LED indikatora (za detekciju klika)
    
    float ventOpenProgress = 0.0f;         // Progress otvaranja prečage (0.0 = zatvorena, 1.0 = otvorena)
    double lastParticleSpawn = 0.0;         // Vreme poslednjeg spawn-a čestice
    bool upKeyPressed = false;              // Flag za debouncing UP tastera
    bool downKeyPressed = false;            // Flag za debouncing DOWN tastera

    
    // ===============================
    // GLAVNA PETLJA (MAIN LOOP)
    // ===============================
    // Glavna petlja aplikacije: input → update → render → swap buffers
    while (!glfwWindowShouldClose(window))
    {
        // Počni merenje vremena frame-a (za frame limiter)
        auto frameStart = std::chrono::high_resolution_clock::now();

        // Proveri ESCAPE taster (izlaz iz aplikacije)
        if (glfwGetKey(window, GLFW_KEY_ESCAPE) == GLFW_PRESS)
            glfwSetWindowShouldClose(window, true);

        // ===============================
        // OBRADA INPUTA
        // ===============================
        processInput(window, targetTemperature, sleepMode, sleepStartTime, isOn, upKeyPressed, downKeyPressed);

        // Konvertuj poziciju miša iz piksela u NDC koordinate
        glfwGetCursorPos(window, &mouseX, &mouseY);  // Uzmi poziciju miša u pikselima
        int fbWidth, fbHeight;
        glfwGetFramebufferSize(window, &fbWidth, &fbHeight);
        float ndcX = (float)(mouseX / fbWidth) * 2.0f - 1.0f;   // Konvertuj X u NDC [-1, 1]
        float ndcY = 1.0f - (float)(mouseY / fbHeight) * 2.0f;  // Konvertuj Y u NDC [-1, 1] (flip-ovano)

        // Proveri klik na LED indikator (uključi/isključi klimu)
        if (mousePressed)
        {
            float dx = ndcX - ledPosX;  // Razlika X koordinata
            float dy = ndcY - ledPosY;  // Razlika Y koordinata
            // Proveri da li je klik unutar LED kruga i da lavor nije pun
            if (dx * dx + dy * dy < ledRadius * ledRadius && !basinFull)
            {
                isOn = !isOn;  // Promeni stanje klime
            }
            mousePressed = false;  // Resetuj flag
        }

        // Izračunaj deltaTime (vreme proteklo od poslednjeg frame-a)
        double currentTime = glfwGetTime();
        float deltaTime = (float)(currentTime - lastTime);
        lastTime = currentTime;

        
        // ===============================
        // UPDATE: TALASI (RIPPLE)
        // ===============================
        // Ažuriraj animaciju talasa na površini vode (eksponencijalno opadanje)
        if (rippleAmplitude > 0.001f)
        {
            rippleTimer += deltaTime;  // Povećaj timer
            rippleAmplitude *= expf(-deltaTime * 2.0f);  // Eksponencijalno opadanje amplitude
            if (rippleAmplitude < 0.001f)  // Ako je amplitude previše mala, resetuj
            {
                rippleAmplitude = 0.0f;
                rippleTimer = 1000.0f;  // Velika vrednost = nema talasa
            }
        }

        // ===============================
        // UPDATE: KREIRANJE KAPLJICA
        // ===============================
        // Kreiraj novu kapljicu svakih 0.5 sekundi ako je klima uključena i lavor nije pun
        if (isOn && !basinFull && currentTime - lastDropTime >= 0.5)
        {
            Drop newDrop;
            newDrop.posX = 0.0f;                    // X pozicija: centar prečage
            newDrop.posY = -0.25f - 0.04f;         // Y pozicija: ispod prečage
            newDrop.velX = 0.0f;                    // Početna X brzina: 0
            newDrop.velY = 0.0f;                    // Početna Y brzina: 0 (počinje da pada)
            drops.push_back(newDrop);               // Dodaj kapljicu u listu
            lastDropTime = currentTime;             // Zabeleži vreme kreiranja
        }

        float waterBottom = -0.55f - 0.25f;

        for (int i = (int)drops.size() - 1; i >= 0; i--)
        {
            float prevY = drops[i].posY;
            drops[i].velY -= gravity * deltaTime;
            drops[i].posX += drops[i].velX * deltaTime;
            drops[i].posY += drops[i].velY * deltaTime;

            float waterSurfaceY = waterBottom + basinFill;
            if (drops[i].posY <= waterSurfaceY)
            {
                rippleTimer = 0.0f;
                rippleX = drops[i].posX;
                rippleAmplitude = 1.0f;
                basinFill += 0.01f;
                if (basinFill > basinMax)
                    basinFill = basinMax;
                drops.erase(drops.begin() + i);
            }
        }

        if (basinFill >= basinMax && !basinFull)
        {
            basinFull = true;
            isOn = false;
        }

        if (sleepMode && isOn)
        {
            double sleepElapsed = currentTime - sleepStartTime;
            if (sleepElapsed >= 10.0)
            {
                sleepMode = false;
                isOn = false;
            }
        }

        updateTemperature(temperature, targetTemperature, isOn, sleepMode, currentTime, sleepStartTime, deltaTime);

        if (isOn && !basinFull && temperature > targetTemperature)
        {
            float tempDiff = temperature - targetTemperature;
            float spawnRate = tempDiff * 2.0f;
            if (spawnRate > 10.0f) spawnRate = 10.0f;
            float spawnInterval = 1.0f / spawnRate;
            if (currentTime - lastParticleSpawn >= spawnInterval)
            {
                float ventTopY = -0.15f;
                float closedHeight = 0.03f;
                float openHeight = 0.08f;
                float currentVentHeight = closedHeight + ventOpenProgress * (openHeight - closedHeight);
                float ventBottomY = ventTopY - currentVentHeight;
                Particle newParticle;
                newParticle.posX = ((float)rand() / RAND_MAX - 0.5f) * 0.7f;
                newParticle.posY = ventBottomY;
                newParticle.velX = ((float)rand() / RAND_MAX - 0.5f) * 0.1f;
                newParticle.velY = -0.3f - ((float)rand() / RAND_MAX) * 0.2f;
                newParticle.life = 1.0f;
                particles.push_back(newParticle);
                lastParticleSpawn = currentTime;
            }
        }

        for (int i = (int)particles.size() - 1; i >= 0; i--)
        {
            particles[i].posX += particles[i].velX * deltaTime;
            particles[i].posY += particles[i].velY * deltaTime;
            particles[i].velY -= 0.5f * deltaTime;
            particles[i].life -= deltaTime * 0.5f;
            if (particles[i].life <= 0.0f || particles[i].posY < -1.0f)
            {
                particles.erase(particles.begin() + i);
            }
        }

        float bodyR, bodyG, bodyB;
        calculateBodyColor(temperature, bodyR, bodyG, bodyB);

        float rotationSpeed = calculateRotationSpeed(isOn && !basinFull, sleepMode, temperature, currentTime, sleepStartTime);
        float rotationAngle = (isOn && !basinFull) ? (float)currentTime * rotationSpeed : 0.0f;

        glClearColor(0.2f, 0.3f, 0.8f, 1.0f);
        glClear(GL_COLOR_BUFFER_BIT);

        glUseProgram(shaderProgram);

        GLint rotationLocation = glGetUniformLocation(shaderProgram, "uRotation");
        glUniform1f(rotationLocation, 0.0f);

        drawRectangle(shaderProgram, bodyRect, bodyR, bodyG, bodyB, 1.0f);
        
        if (isOn && !basinFull)
        {
            ventOpenProgress += deltaTime * 0.5f;
            if (ventOpenProgress > 1.0f)
                ventOpenProgress = 1.0f;
        }
        else
        {
            ventOpenProgress -= deltaTime * 0.5f;
            if (ventOpenProgress < 0.0f)
                ventOpenProgress = 0.0f;
        }
        
        float closedHeight = 0.03f;
        float openHeight = 0.08f;
        float currentHeight = closedHeight + ventOpenProgress * (openHeight - closedHeight);
        float ventTopY = -0.15f;
        float ventBottomY = ventTopY - currentHeight;
        float ventVertices[] = {
            -0.35f, ventTopY, 0.0f, 0.0f,
             0.35f, ventTopY, 1.0f, 0.0f,
            -0.35f, ventBottomY, 0.0f, 1.0f,
             0.35f, ventBottomY, 1.0f, 1.0f
        };
        
        glBindVertexArray(ventRect.VAO);
        glBindBuffer(GL_ARRAY_BUFFER, ventRect.VBO);
        glBufferData(GL_ARRAY_BUFFER, sizeof(ventVertices), ventVertices, GL_DYNAMIC_DRAW);
        
        glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, 4 * sizeof(float), (void*)0);
        glEnableVertexAttribArray(0);
        glVertexAttribPointer(1, 2, GL_FLOAT, GL_FALSE, 4 * sizeof(float), (void*)(2 * sizeof(float)));
        glEnableVertexAttribArray(1);
        
        GLint colorLocation = glGetUniformLocation(shaderProgram, "uColor");
        glUniform4f(colorLocation, 0.0f, 0.0f, 0.0f, 1.0f);
        
        GLint useTextureLocation = glGetUniformLocation(shaderProgram, "uUseTexture");
        glUniform1i(useTextureLocation, 0);
        
        glUniform1f(rotationLocation, 0.0f);
        
        GLint rotationCenterLocation = glGetUniformLocation(shaderProgram, "uRotationCenter");
        glUniform2f(rotationCenterLocation, 0.0f, 0.0f);
        
        glDrawArrays(GL_TRIANGLE_STRIP, 0, 4);
        glBindVertexArray(0);

        glUniform1i(useTextureLocation, 0);

        drawRectangle(shaderProgram, basinRect, 0.9f, 0.9f, 0.9f, 0.3f);

        if (basinFill > 0.0f)
        {
            float waterHeight = basinFill;
            float waterBottom = -0.55f - 0.25f;
            float basinWidth = 0.9f;
            float basinLeft = -basinWidth * 0.5f;
            float basinRight = basinWidth * 0.5f;
            int segments = 30;
            
            float* vertices = new float[(segments + 1) * 2 * 2];
            
            for (int i = 0; i <= segments; i++)
            {
                float t = (float)i / (float)segments;
                float x = basinLeft + t * basinWidth;
                
                float d = x - rippleX;
                float wave = sinf(d * 20.0f - rippleTimer * 6.0f) / (1.0f + fabsf(d) * 15.0f) * rippleAmplitude;
                
                float topY = waterBottom + waterHeight + wave * 0.02f;
                float bottomY = waterBottom;
                
                vertices[i * 4] = x;
                vertices[i * 4 + 1] = bottomY;
                vertices[i * 4 + 2] = x;
                vertices[i * 4 + 3] = topY;
            }
            
            glBindVertexArray(waterRect.VAO);
            glBindBuffer(GL_ARRAY_BUFFER, waterRect.VBO);
            glBufferData(GL_ARRAY_BUFFER, sizeof(float) * (segments + 1) * 2 * 2, vertices, GL_DYNAMIC_DRAW);
            
            glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, 2 * sizeof(float), (void*)0);
            glEnableVertexAttribArray(0);
            glDisableVertexAttribArray(1);
            
            GLint colorLocation = glGetUniformLocation(shaderProgram, "uColor");
            glUniform4f(colorLocation, 0.5f, 0.7f, 1.0f, 0.8f);
            
            GLint useTextureLocation = glGetUniformLocation(shaderProgram, "uUseTexture");
            glUniform1i(useTextureLocation, 0);
            
            GLint rotationLocation = glGetUniformLocation(shaderProgram, "uRotation");
            glUniform1f(rotationLocation, 0.0f);
            
            GLint rotationCenterLocation = glGetUniformLocation(shaderProgram, "uRotationCenter");
            glUniform2f(rotationCenterLocation, 0.0f, 0.0f);
            
            glDrawArrays(GL_TRIANGLE_STRIP, 0, (segments + 1) * 2);
            
            glBindBuffer(GL_ARRAY_BUFFER, 0);
            glBindVertexArray(0);
            
            delete[] vertices;
        }

        if (isOn && !basinFull)
            drawCircle(shaderProgram, ledIndicator, 0.0f, 1.0f, 0.0f, 1.0f);
        else
            drawCircle(shaderProgram, ledIndicator, 1.0f, 0.0f, 0.0f, 1.0f);

        glUniform1i(useTextureLocation, 0);
        glBindTexture(GL_TEXTURE_2D, 0);

        for (size_t i = 0; i < drops.size(); i++)
        {
            float dropX = drops[i].posX;
            float dropY = drops[i].posY;
            
            float* dropVertices = new float[(16 + 2) * 2];
            dropVertices[0] = dropX;
            dropVertices[1] = dropY;
            
            float dropRadius = 0.01f;
            for (int j = 0; j <= 16; j++)
            {
                float angle = 2.0f * 3.14159265359f * j / 16;
                dropVertices[(j + 1) * 2] = dropX + dropRadius * cosf(angle);
                dropVertices[(j + 1) * 2 + 1] = dropY + dropRadius * sinf(angle);
            }
            
            GLuint tempDropVAO, tempDropVBO;
            glGenVertexArrays(1, &tempDropVAO);
            glGenBuffers(1, &tempDropVBO);
            
            glBindVertexArray(tempDropVAO);
            glBindBuffer(GL_ARRAY_BUFFER, tempDropVBO);
            glBufferData(GL_ARRAY_BUFFER, sizeof(float) * (16 + 2) * 2, dropVertices, GL_STATIC_DRAW);
            
            glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, 2 * sizeof(float), (void*)0);
            glEnableVertexAttribArray(0);
            
            GLint colorLocation = glGetUniformLocation(shaderProgram, "uColor");
            glUniform4f(colorLocation, 0.5f, 0.7f, 1.0f, 1.0f);
            
            glUniform1i(useTextureLocation, 0);
            
            glUniform1f(rotationLocation, 0.0f);
            
            GLint rotationCenterLocation = glGetUniformLocation(shaderProgram, "uRotationCenter");
            glUniform2f(rotationCenterLocation, 0.0f, 0.0f);
            
            glDrawArrays(GL_TRIANGLE_FAN, 0, 17);
            
            glBindVertexArray(0);
            glDeleteVertexArrays(1, &tempDropVAO);
            glDeleteBuffers(1, &tempDropVBO);
            delete[] dropVertices;
        }

        glUniform1f(rotationLocation, rotationAngle);
        glUniform2f(rotationCenterLocation, -0.3f, 0.0f);
        drawCircle(shaderProgram, fanCircle, 0.7f, 0.7f, 0.7f, 1.0f, -0.3f, 0.0f);
        drawFanLines(shaderProgram, fanLines, 0.2f, 0.2f, 0.2f, 1.0f, -0.3f, 0.0f);

        glEnable(GL_BLEND);
        glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
        for (size_t i = 0; i < particles.size(); i++)
        {
            float particleAlpha = particles[i].life;
            if (particleAlpha > 1.0f) particleAlpha = 1.0f;
            if (particleAlpha < 0.0f) particleAlpha = 0.0f;
            float particleSize = 0.015f;
            Circle particleCircle = createCircle(particles[i].posX, particles[i].posY, particleSize, 16);
            drawCircle(shaderProgram, particleCircle, 1.0f, 1.0f, 1.0f, particleAlpha * 0.7f, particles[i].posX, particles[i].posY);
            glDeleteVertexArrays(1, &particleCircle.VAO);
            glDeleteBuffers(1, &particleCircle.VBO);
        }
        glDisable(GL_BLEND);

        int acState = 0;
        if (isOn && !basinFull)
        {
            if (temperature > targetTemperature + 0.1f)
                acState = 1;
            else if (temperature < targetTemperature - 0.1f)
                acState = 2;
        }

        drawRectangle(shaderProgram, screen1Rect, 0.2f, 0.2f, 0.2f, 1.0f);
        drawRectangle(shaderProgram, screen2Rect, 0.2f, 0.2f, 0.2f, 1.0f);
        drawRectangle(shaderProgram, screen3Rect, 0.2f, 0.2f, 0.2f, 1.0f);



        int measuredTemp = (int)temperature;
        int measuredTens = measuredTemp / 10;
        int measuredOnes = measuredTemp % 10;
        
        draw7SegmentDigit(shaderProgram, measuredTens, 0.2f - 0.015f, 0.05f, 0.05f);
        draw7SegmentDigit(shaderProgram, measuredOnes, 0.2f + 0.015f, 0.05f, 0.05f);

        int desiredTemp = (int)targetTemperature;
        int desiredTens = desiredTemp / 10;
        int desiredOnes = desiredTemp % 10;
        
        draw7SegmentDigit(shaderProgram, desiredTens, 0.28f - 0.015f, 0.05f, 0.05f);
        draw7SegmentDigit(shaderProgram, desiredOnes, 0.28f + 0.015f, 0.05f, 0.05f);

        if (acState == 1)
            drawSnowIcon(shaderProgram, 0.36f, 0.05f, 0.05f);
        else if (acState == 2)
            drawFireIcon(shaderProgram, 0.36f, 0.05f, 0.05f);
        else if (isOn)
            drawCheckIcon(shaderProgram, 0.36f, 0.05f, 0.05f);

        glEnable(GL_BLEND);
        glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
        drawTexturedRectangle(shaderProgram, studentInfoRect, studentInfoTexture, 1.0f, 1.0f, 1.0f, 1.0f);
        glDisable(GL_BLEND);

        glfwSwapBuffers(window);
        glfwPollEvents();

        auto frameEnd = std::chrono::high_resolution_clock::now();
        auto frameDuration = std::chrono::duration_cast<std::chrono::microseconds>(frameEnd - frameStart);
        auto targetFrameTime = std::chrono::microseconds(1000000 / 75);
        if (frameDuration < targetFrameTime)
        {
            std::this_thread::sleep_for(targetFrameTime - frameDuration);
        }
    }

    glDeleteVertexArrays(1, &bodyRect.VAO);
    glDeleteBuffers(1, &bodyRect.VBO);
    glDeleteVertexArrays(1, &ventRect.VAO);
    glDeleteBuffers(1, &ventRect.VBO);
    glDeleteVertexArrays(1, &fanCircle.VAO);
    glDeleteBuffers(1, &fanCircle.VBO);
    glDeleteVertexArrays(1, &fanLines.VAO);
    glDeleteBuffers(1, &fanLines.VBO);
    glDeleteVertexArrays(1, &ledIndicator.VAO);
    glDeleteBuffers(1, &ledIndicator.VBO);
    glDeleteVertexArrays(1, &basinRect.VAO);
    glDeleteBuffers(1, &basinRect.VBO);
    glDeleteVertexArrays(1, &waterRect.VAO);
    glDeleteBuffers(1, &waterRect.VBO);
    glDeleteVertexArrays(1, &screen1Rect.VAO);
    glDeleteBuffers(1, &screen1Rect.VBO);
    glDeleteVertexArrays(1, &screen2Rect.VAO);
    glDeleteBuffers(1, &screen2Rect.VBO);
    glDeleteVertexArrays(1, &screen3Rect.VAO);
    glDeleteBuffers(1, &screen3Rect.VBO);
    glDeleteVertexArrays(1, &uiVAO);
    glDeleteBuffers(1, &uiVBO);
    if (digitsTexture != 0) glDeleteTextures(1, &digitsTexture);
    if (fireTexture != 0) glDeleteTextures(1, &fireTexture);
    if (snowTexture != 0) glDeleteTextures(1, &snowTexture);
    if (checkTexture != 0) glDeleteTextures(1, &checkTexture);
    if (studentInfoTexture != 0) glDeleteTextures(1, &studentInfoTexture);
    glDeleteVertexArrays(1, &studentInfoRect.VAO);
    glDeleteBuffers(1, &studentInfoRect.VBO);
    glDeleteProgram(shaderProgram);

    glfwTerminate();
    return 0;
}

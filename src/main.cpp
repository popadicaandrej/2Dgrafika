#include <glad/glad.h>
#define GLFW_INCLUDE_NONE
#include <GLFW/glfw3.h>
#include <iostream>
#include <cmath>
#include <chrono>
#include <thread>
#include <vector>
#include <cstdlib>
#include <cstring>
#define STB_IMAGE_IMPLEMENTATION
#include <stb_image.h>

const char* vertexShaderSource = "#version 330 core\n"
    "layout (location = 0) in vec2 aPos;\n"
    "layout (location = 1) in vec2 aTexCoord;\n"
    "uniform float uRotation;\n"
    "uniform vec2 uRotationCenter;\n"
    "out vec2 TexCoord;\n"
    "void main()\n"
    "{\n"
    "   vec2 pos = aPos - uRotationCenter;\n"
    "   float cosR = cos(uRotation);\n"
    "   float sinR = sin(uRotation);\n"
    "   float x = pos.x * cosR - pos.y * sinR;\n"
    "   float y = pos.x * sinR + pos.y * cosR;\n"
    "   gl_Position = vec4(x + uRotationCenter.x, y + uRotationCenter.y, 0.0, 1.0);\n"
    "   TexCoord = aTexCoord;\n"
    "}\0";

const char* fragmentShaderSource = "#version 330 core\n"
    "out vec4 FragColor;\n"
    "uniform vec4 uColor;\n"
    "uniform sampler2D uTexture;\n"
    "uniform bool uUseTexture;\n"
    "in vec2 TexCoord;\n"
    "void main()\n"
    "{\n"
    "   if (uUseTexture)\n"
    "       FragColor = texture(uTexture, TexCoord) * uColor;\n"
    "   else\n"
    "       FragColor = uColor;\n"
    "}\0";

double mouseX = 0.0;
double mouseY = 0.0;
bool mousePressed = false;

float basinFill = 0.0f;
float basinMax = 0.4f;
double lastBasinTick = 0.0;
bool basinFull = false;

#define GL_TEXTURE0 0x84C0
#define GL_TEXTURE_2D 0x0DE1
#define GL_RGBA 0x1908
#define GL_UNSIGNED_BYTE 0x1401
#define GL_NEAREST 0x2600
#define GL_LINEAR 0x2601
#define GL_TEXTURE_MIN_FILTER 0x2801
#define GL_TEXTURE_MAG_FILTER 0x2800
#define GL_BLEND 0x0BE2
#define GL_SRC_ALPHA 0x0302
#define GL_ONE_MINUS_SRC_ALPHA 0x0303

typedef void (APIENTRY *PFNGLACTIVETEXTUREPROC)(GLenum texture);
typedef void (APIENTRY *PFNGLBINDTEXTUREPROC)(GLenum target, GLuint texture);
typedef void (APIENTRY *PFNGLGENTEXTURESPROC)(GLsizei n, GLuint *textures);
typedef void (APIENTRY *PFNGLTEXIMAGE2DPROC)(GLenum target, GLint level, GLint internalformat, GLsizei width, GLsizei height, GLint border, GLenum format, GLenum type, const void *pixels);
typedef void (APIENTRY *PFNGLTEXPARAMETERIPROC)(GLenum target, GLenum pname, GLint param);
typedef void (APIENTRY *PFNGLDELETETEXTURESPROC)(GLsizei n, const GLuint *textures);
typedef void (APIENTRY *PFNGLENABLEPROC)(GLenum cap);
typedef void (APIENTRY *PFNGLDISABLEPROC)(GLenum cap);
typedef void (APIENTRY *PFNGLBLENDFUNCPROC)(GLenum sfactor, GLenum dfactor);

PFNGLACTIVETEXTUREPROC glActiveTexture = nullptr;
PFNGLBINDTEXTUREPROC glBindTexture = nullptr;
PFNGLGENTEXTURESPROC glGenTextures = nullptr;
PFNGLTEXIMAGE2DPROC glTexImage2D = nullptr;
PFNGLTEXPARAMETERIPROC glTexParameteri = nullptr;
PFNGLDELETETEXTURESPROC glDeleteTextures = nullptr;
PFNGLENABLEPROC glEnable = nullptr;
PFNGLDISABLEPROC glDisable = nullptr;
PFNGLBLENDFUNCPROC glBlendFunc = nullptr;

struct Drop {
    float posX;
    float posY;
    float velX;
    float velY;
};

std::vector<Drop> drops;
double lastDropTime = 0.0;
float gravity = 2.5f;

float rippleTimer = 1000.0f;
float rippleX = 0.0f;
float rippleAmplitude = 0.0f;

struct Particle {
    float posX;
    float posY;
    float velX;
    float velY;
    float life;
};

std::vector<Particle> particles;
double lastParticleSpawn = 0.0;

void mouseButtonCallback(GLFWwindow* window, int button, int action, int mods)
{
    if (button == GLFW_MOUSE_BUTTON_LEFT && action == GLFW_PRESS)
    {
        mousePressed = true;
    }
}

GLuint createShaderProgram()
{
    GLuint vertexShader = glCreateShader(GL_VERTEX_SHADER);
    glShaderSource(vertexShader, 1, &vertexShaderSource, NULL);
    glCompileShader(vertexShader);

    GLint success;
    GLchar infoLog[512];
    glGetShaderiv(vertexShader, GL_COMPILE_STATUS, &success);
    if (!success)
    {
        glGetShaderInfoLog(vertexShader, 512, NULL, infoLog);
        std::cout << "Greška: Kompajliranje vertex shader-a\n" << infoLog << std::endl;
    }

    GLuint fragmentShader = glCreateShader(GL_FRAGMENT_SHADER);
    glShaderSource(fragmentShader, 1, &fragmentShaderSource, NULL);
    glCompileShader(fragmentShader);

    glGetShaderiv(fragmentShader, GL_COMPILE_STATUS, &success);
    if (!success)
    {
        glGetShaderInfoLog(fragmentShader, 512, NULL, infoLog);
        std::cout << "Greška: Kompajliranje fragment shader-a\n" << infoLog << std::endl;
    }

    GLuint shaderProgram = glCreateProgram();
    glAttachShader(shaderProgram, vertexShader);
    glAttachShader(shaderProgram, fragmentShader);
    glLinkProgram(shaderProgram);

    glGetProgramiv(shaderProgram, GL_LINK_STATUS, &success);
    if (!success)
    {
        glGetProgramInfoLog(shaderProgram, 512, NULL, infoLog);
        std::cout << "Greška: Linkovanje shader programa\n" << infoLog << std::endl;
    }

    glDeleteShader(vertexShader);
    glDeleteShader(fragmentShader);

    return shaderProgram;
}

struct Rectangle {
    GLuint VAO;
    GLuint VBO;
    float centerX;
    float centerY;
    float width;
    float height;
};

Rectangle createRectangle(float centerX, float centerY, float width, float height)
{
    Rectangle rect;
    rect.centerX = centerX;
    rect.centerY = centerY;
    rect.width = width;
    rect.height = height;

    float halfWidth = width * 0.5f;
    float halfHeight = height * 0.5f;

    float vertices[] = {
        centerX - halfWidth, centerY - halfHeight, 0.0f, 0.0f,
        centerX + halfWidth, centerY - halfHeight, 1.0f, 0.0f,
        centerX - halfWidth, centerY + halfHeight, 0.0f, 1.0f,
        centerX + halfWidth, centerY + halfHeight, 1.0f, 1.0f
    };

    glGenVertexArrays(1, &rect.VAO);
    glGenBuffers(1, &rect.VBO);

    glBindVertexArray(rect.VAO);
    glBindBuffer(GL_ARRAY_BUFFER, rect.VBO);
    glBufferData(GL_ARRAY_BUFFER, sizeof(vertices), vertices, GL_STATIC_DRAW);

    glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, 4 * sizeof(float), (void*)0);
    glEnableVertexAttribArray(0);
    glVertexAttribPointer(1, 2, GL_FLOAT, GL_FALSE, 4 * sizeof(float), (void*)(2 * sizeof(float)));
    glEnableVertexAttribArray(1);

    glBindBuffer(GL_ARRAY_BUFFER, 0);
    glBindVertexArray(0);

    return rect;
}

void drawRectangle(GLuint shaderProgram, const Rectangle& rect, float r, float g, float b, float a)
{
    GLint colorLocation = glGetUniformLocation(shaderProgram, "uColor");
    glUniform4f(colorLocation, r, g, b, a);

    GLint useTextureLocation = glGetUniformLocation(shaderProgram, "uUseTexture");
    glUniform1i(useTextureLocation, 0);

    GLint rotationLocation = glGetUniformLocation(shaderProgram, "uRotation");
    glUniform1f(rotationLocation, 0.0f);

    GLint rotationCenterLocation = glGetUniformLocation(shaderProgram, "uRotationCenter");
    glUniform2f(rotationCenterLocation, 0.0f, 0.0f);

    glBindVertexArray(rect.VAO);
    glDrawArrays(GL_TRIANGLE_STRIP, 0, 4);
    glBindVertexArray(0);
}

void drawTexturedRectangle(GLuint shaderProgram, const Rectangle& rect, GLuint texture, float r, float g, float b, float a)
{
    glBindVertexArray(rect.VAO);
    glBindBuffer(GL_ARRAY_BUFFER, rect.VBO);
    
    glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, 4 * sizeof(float), (void*)0);
    glEnableVertexAttribArray(0);
    glVertexAttribPointer(1, 2, GL_FLOAT, GL_FALSE, 4 * sizeof(float), (void*)(2 * sizeof(float)));
    glEnableVertexAttribArray(1);

    GLint colorLocation = glGetUniformLocation(shaderProgram, "uColor");
    glUniform4f(colorLocation, r, g, b, a);

    GLint useTextureLocation = glGetUniformLocation(shaderProgram, "uUseTexture");
    glUniform1i(useTextureLocation, 1);

    GLint textureLocation = glGetUniformLocation(shaderProgram, "uTexture");
    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, texture);
    glUniform1i(textureLocation, 0);

    GLint rotationLocation = glGetUniformLocation(shaderProgram, "uRotation");
    glUniform1f(rotationLocation, 0.0f);

    GLint rotationCenterLocation = glGetUniformLocation(shaderProgram, "uRotationCenter");
    glUniform2f(rotationCenterLocation, 0.0f, 0.0f);

    glDrawArrays(GL_TRIANGLE_STRIP, 0, 4);
    
    glBindBuffer(GL_ARRAY_BUFFER, 0);
    glBindVertexArray(0);
    glBindTexture(GL_TEXTURE_2D, 0);
    glUniform1i(useTextureLocation, 0);
}

void drawSegment(GLuint shaderProgram, float x, float y, float w, float h)
{
    float vertices[] = {
        x - w * 0.5f, y - h * 0.5f, 0.0f, 0.0f,
        x + w * 0.5f, y - h * 0.5f, 1.0f, 0.0f,
        x - w * 0.5f, y + h * 0.5f, 0.0f, 1.0f,
        x + w * 0.5f, y + h * 0.5f, 1.0f, 1.0f
    };
    
    GLuint tempVAO, tempVBO;
    glGenVertexArrays(1, &tempVAO);
    glGenBuffers(1, &tempVBO);
    glBindVertexArray(tempVAO);
    glBindBuffer(GL_ARRAY_BUFFER, tempVBO);
    glBufferData(GL_ARRAY_BUFFER, sizeof(vertices), vertices, GL_STATIC_DRAW);
    glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, 4 * sizeof(float), (void*)0);
    glEnableVertexAttribArray(0);
    glVertexAttribPointer(1, 2, GL_FLOAT, GL_FALSE, 4 * sizeof(float), (void*)(2 * sizeof(float)));
    glEnableVertexAttribArray(1);
    
    GLint useTextureLocation = glGetUniformLocation(shaderProgram, "uUseTexture");
    glUniform1i(useTextureLocation, 0);
    GLint rotationLocation = glGetUniformLocation(shaderProgram, "uRotation");
    glUniform1f(rotationLocation, 0.0f);
    GLint rotationCenterLocation = glGetUniformLocation(shaderProgram, "uRotationCenter");
    glUniform2f(rotationCenterLocation, 0.0f, 0.0f);
    
    glDrawArrays(GL_TRIANGLE_STRIP, 0, 4);
    
    glDeleteVertexArrays(1, &tempVAO);
    glDeleteBuffers(1, &tempVBO);
}

void draw7SegmentDigit(GLuint shaderProgram, int digit, float x, float y, float size)
{
    if (digit < 0 || digit > 9)
        return;
    
    bool segments[10][7] = {
        {1,1,1,1,1,1,0},
        {0,1,1,0,0,0,0},
        {1,1,0,1,1,0,1},
        {1,1,1,1,0,0,1},
        {0,1,1,0,0,1,1},
        {1,0,1,1,0,1,1},
        {1,0,1,1,1,1,1},
        {1,1,1,0,0,0,0},
        {1,1,1,1,1,1,1},
        {1,1,1,1,0,1,1}
    };
    
    float segW = size * 0.18f;
    float segH = size * 0.12f;
    float segThick = size * 0.045f;
    float outlineThick = segThick + size * 0.008f;
    float centerX = x;
    float centerY = y;
    
    GLint colorLocation = glGetUniformLocation(shaderProgram, "uColor");
    
    if (segments[digit][0])
    {
        glUniform4f(colorLocation, 0.0f, 0.0f, 0.0f, 1.0f);
        drawSegment(shaderProgram, centerX, centerY + size * 0.3f, segW, outlineThick);
        glUniform4f(colorLocation, 1.0f, 1.0f, 1.0f, 1.0f);
        drawSegment(shaderProgram, centerX, centerY + size * 0.3f, segW, segThick);
    }
    if (segments[digit][1])
    {
        glUniform4f(colorLocation, 0.0f, 0.0f, 0.0f, 1.0f);
        drawSegment(shaderProgram, centerX + size * 0.15f, centerY + size * 0.15f, outlineThick, segH);
        glUniform4f(colorLocation, 1.0f, 1.0f, 1.0f, 1.0f);
        drawSegment(shaderProgram, centerX + size * 0.15f, centerY + size * 0.15f, segThick, segH);
    }
    if (segments[digit][2])
    {
        glUniform4f(colorLocation, 0.0f, 0.0f, 0.0f, 1.0f);
        drawSegment(shaderProgram, centerX + size * 0.15f, centerY - size * 0.15f, outlineThick, segH);
        glUniform4f(colorLocation, 1.0f, 1.0f, 1.0f, 1.0f);
        drawSegment(shaderProgram, centerX + size * 0.15f, centerY - size * 0.15f, segThick, segH);
    }
    if (segments[digit][3])
    {
        glUniform4f(colorLocation, 0.0f, 0.0f, 0.0f, 1.0f);
        drawSegment(shaderProgram, centerX, centerY - size * 0.3f, segW, outlineThick);
        glUniform4f(colorLocation, 1.0f, 1.0f, 1.0f, 1.0f);
        drawSegment(shaderProgram, centerX, centerY - size * 0.3f, segW, segThick);
    }
    if (segments[digit][4])
    {
        glUniform4f(colorLocation, 0.0f, 0.0f, 0.0f, 1.0f);
        drawSegment(shaderProgram, centerX - size * 0.15f, centerY - size * 0.15f, outlineThick, segH);
        glUniform4f(colorLocation, 1.0f, 1.0f, 1.0f, 1.0f);
        drawSegment(shaderProgram, centerX - size * 0.15f, centerY - size * 0.15f, segThick, segH);
    }
    if (segments[digit][5])
    {
        glUniform4f(colorLocation, 0.0f, 0.0f, 0.0f, 1.0f);
        drawSegment(shaderProgram, centerX - size * 0.15f, centerY + size * 0.15f, outlineThick, segH);
        glUniform4f(colorLocation, 1.0f, 1.0f, 1.0f, 1.0f);
        drawSegment(shaderProgram, centerX - size * 0.15f, centerY + size * 0.15f, segThick, segH);
    }
    if (segments[digit][6])
    {
        glUniform4f(colorLocation, 0.0f, 0.0f, 0.0f, 1.0f);
        drawSegment(shaderProgram, centerX, centerY, segW, outlineThick);
        glUniform4f(colorLocation, 1.0f, 1.0f, 1.0f, 1.0f);
        drawSegment(shaderProgram, centerX, centerY, segW, segThick);
    }
}

void drawFireIcon(GLuint shaderProgram, float x, float y, float size)
{
    GLint colorLocation = glGetUniformLocation(shaderProgram, "uColor");
    glUniform4f(colorLocation, 1.0f, 0.3f, 0.0f, 1.0f);
    
    float vertices1[] = {
        x, y + size * 0.3f, 0.0f, 0.0f,
        x + size * 0.2f, y - size * 0.2f, 1.0f, 0.0f,
        x - size * 0.15f, y - size * 0.1f, 0.0f, 1.0f
    };
    
    float vertices2[] = {
        x + size * 0.1f, y + size * 0.2f, 0.0f, 0.0f,
        x + size * 0.3f, y - size * 0.3f, 1.0f, 0.0f,
        x, y - size * 0.2f, 0.0f, 1.0f
    };
    
    GLuint tempVAO, tempVBO;
    glGenVertexArrays(1, &tempVAO);
    glGenBuffers(1, &tempVBO);
    glBindVertexArray(tempVAO);
    glBindBuffer(GL_ARRAY_BUFFER, tempVBO);
    
    GLint useTextureLocation = glGetUniformLocation(shaderProgram, "uUseTexture");
    glUniform1i(useTextureLocation, 0);
    GLint rotationLocation = glGetUniformLocation(shaderProgram, "uRotation");
    glUniform1f(rotationLocation, 0.0f);
    GLint rotationCenterLocation = glGetUniformLocation(shaderProgram, "uRotationCenter");
    glUniform2f(rotationCenterLocation, 0.0f, 0.0f);
    
    glBufferData(GL_ARRAY_BUFFER, sizeof(vertices1), vertices1, GL_STATIC_DRAW);
    glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, 4 * sizeof(float), (void*)0);
    glEnableVertexAttribArray(0);
    glVertexAttribPointer(1, 2, GL_FLOAT, GL_FALSE, 4 * sizeof(float), (void*)(2 * sizeof(float)));
    glEnableVertexAttribArray(1);
    glDrawArrays(GL_TRIANGLES, 0, 3);
    
    glBufferData(GL_ARRAY_BUFFER, sizeof(vertices2), vertices2, GL_STATIC_DRAW);
    glDrawArrays(GL_TRIANGLES, 0, 3);
    
    glDeleteVertexArrays(1, &tempVAO);
    glDeleteBuffers(1, &tempVBO);
}

void drawSnowIcon(GLuint shaderProgram, float x, float y, float size)
{
    GLint colorLocation = glGetUniformLocation(shaderProgram, "uColor");
    glUniform4f(colorLocation, 0.7f, 0.9f, 1.0f, 1.0f);
    
    GLint useTextureLocation = glGetUniformLocation(shaderProgram, "uUseTexture");
    glUniform1i(useTextureLocation, 0);
    GLint rotationLocation = glGetUniformLocation(shaderProgram, "uRotation");
    glUniform1f(rotationLocation, 0.0f);
    GLint rotationCenterLocation = glGetUniformLocation(shaderProgram, "uRotationCenter");
    glUniform2f(rotationCenterLocation, 0.0f, 0.0f);
    
    float lineThick = size * 0.02f;
    drawSegment(shaderProgram, x, y, lineThick, size * 0.4f);
    drawSegment(shaderProgram, x, y, size * 0.4f, lineThick);
    drawSegment(shaderProgram, x + size * 0.15f, y + size * 0.15f, lineThick, size * 0.25f);
    drawSegment(shaderProgram, x - size * 0.15f, y - size * 0.15f, lineThick, size * 0.25f);
    drawSegment(shaderProgram, x - size * 0.15f, y + size * 0.15f, lineThick, size * 0.25f);
    drawSegment(shaderProgram, x + size * 0.15f, y - size * 0.15f, lineThick, size * 0.25f);
}

void drawCheckIcon(GLuint shaderProgram, float x, float y, float size)
{
    GLint colorLocation = glGetUniformLocation(shaderProgram, "uColor");
    glUniform4f(colorLocation, 0.0f, 1.0f, 0.0f, 1.0f);
    
    GLint useTextureLocation = glGetUniformLocation(shaderProgram, "uUseTexture");
    glUniform1i(useTextureLocation, 0);
    GLint rotationLocation = glGetUniformLocation(shaderProgram, "uRotation");
    glUniform1f(rotationLocation, 0.0f);
    GLint rotationCenterLocation = glGetUniformLocation(shaderProgram, "uRotationCenter");
    glUniform2f(rotationCenterLocation, 0.0f, 0.0f);
    
    float thick = size * 0.03f;
    drawSegment(shaderProgram, x - size * 0.1f, y, thick, size * 0.15f);
    drawSegment(shaderProgram, x, y - size * 0.1f, size * 0.2f, thick);
}

struct Circle {
    GLuint VAO;
    GLuint VBO;
    int vertexCount;
};

Circle createCircle(float centerX, float centerY, float radius, int segments)
{
    Circle circle;
    circle.vertexCount = segments + 2;

    float* vertices = new float[(segments + 2) * 2];
    
    vertices[0] = centerX;
    vertices[1] = centerY;

    for (int i = 0; i <= segments; i++)
    {
        float angle = 2.0f * 3.14159265359f * i / segments;
        vertices[(i + 1) * 2] = centerX + radius * cosf(angle);
        vertices[(i + 1) * 2 + 1] = centerY + radius * sinf(angle);
    }

    glGenVertexArrays(1, &circle.VAO);
    glGenBuffers(1, &circle.VBO);

    glBindVertexArray(circle.VAO);
    glBindBuffer(GL_ARRAY_BUFFER, circle.VBO);
    glBufferData(GL_ARRAY_BUFFER, sizeof(float) * (segments + 2) * 2, vertices, GL_STATIC_DRAW);

    glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, 2 * sizeof(float), (void*)0);
    glEnableVertexAttribArray(0);

    glBindBuffer(GL_ARRAY_BUFFER, 0);
    glBindVertexArray(0);

    delete[] vertices;

    return circle;
}

void drawCircle(GLuint shaderProgram, const Circle& circle, float r, float g, float b, float a, float centerX = 0.0f, float centerY = 0.0f)
{
    GLint colorLocation = glGetUniformLocation(shaderProgram, "uColor");
    glUniform4f(colorLocation, r, g, b, a);

    GLint rotationCenterLocation = glGetUniformLocation(shaderProgram, "uRotationCenter");
    glUniform2f(rotationCenterLocation, centerX, centerY);

    glBindVertexArray(circle.VAO);
    glDrawArrays(GL_TRIANGLE_FAN, 0, circle.vertexCount);
    glBindVertexArray(0);
}

struct FanLines {
    GLuint VAO;
    GLuint VBO;
    int lineCount;
};

FanLines createFanLines(float centerX, float centerY, float radius, int numLines)
{
    FanLines lines;
    lines.lineCount = numLines;

    float* vertices = new float[numLines * 4];

    for (int i = 0; i < numLines; i++)
    {
        float angle = 2.0f * 3.14159265359f * i / numLines;
        vertices[i * 4] = centerX;
        vertices[i * 4 + 1] = centerY;
        vertices[i * 4 + 2] = centerX + radius * cosf(angle);
        vertices[i * 4 + 3] = centerY + radius * sinf(angle);
    }

    glGenVertexArrays(1, &lines.VAO);
    glGenBuffers(1, &lines.VBO);

    glBindVertexArray(lines.VAO);
    glBindBuffer(GL_ARRAY_BUFFER, lines.VBO);
    glBufferData(GL_ARRAY_BUFFER, sizeof(float) * numLines * 4, vertices, GL_STATIC_DRAW);

    glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, 2 * sizeof(float), (void*)0);
    glEnableVertexAttribArray(0);

    glBindBuffer(GL_ARRAY_BUFFER, 0);
    glBindVertexArray(0);

    delete[] vertices;

    return lines;
}

void drawFanLines(GLuint shaderProgram, const FanLines& lines, float r, float g, float b, float a, float centerX = 0.0f, float centerY = 0.0f)
{
    GLint colorLocation = glGetUniformLocation(shaderProgram, "uColor");
    glUniform4f(colorLocation, r, g, b, a);

    GLint rotationCenterLocation = glGetUniformLocation(shaderProgram, "uRotationCenter");
    glUniform2f(rotationCenterLocation, centerX, centerY);

    glBindVertexArray(lines.VAO);
    glDrawArrays(GL_LINES, 0, lines.lineCount * 2);
    glBindVertexArray(0);
}

void framebuffer_size_callback(GLFWwindow* window, int width, int height)
{
    glViewport(0, 0, width, height);
}

void processInput(GLFWwindow* window, float& targetTemperature, bool& sleepMode, double& sleepStartTime, bool& isOn, bool& upKeyPressed, bool& downKeyPressed)
{
    if (glfwGetKey(window, GLFW_KEY_ESCAPE) == GLFW_PRESS)
        glfwSetWindowShouldClose(window, true);
    
    if (glfwGetKey(window, GLFW_KEY_SPACE) == GLFW_PRESS)
    {
        basinFill = 0.0f;
        basinFull = false;
    }
    
    if (glfwGetKey(window, GLFW_KEY_S) == GLFW_PRESS && isOn && !sleepMode)
    {
        sleepMode = true;
        sleepStartTime = glfwGetTime();
    }
    
    if (glfwGetKey(window, GLFW_KEY_UP) == GLFW_PRESS && !upKeyPressed)
    {
        upKeyPressed = true;
        targetTemperature += 1.0f;
        if (targetTemperature > 30.0f)
            targetTemperature = 30.0f;
    }
    else if (glfwGetKey(window, GLFW_KEY_UP) == GLFW_RELEASE)
    {
        upKeyPressed = false;
    }
    
    if (glfwGetKey(window, GLFW_KEY_DOWN) == GLFW_PRESS && !downKeyPressed)
    {
        downKeyPressed = true;
        targetTemperature -= 1.0f;
        if (targetTemperature < 18.0f)
            targetTemperature = 18.0f;
    }
    else if (glfwGetKey(window, GLFW_KEY_DOWN) == GLFW_RELEASE)
    {
        downKeyPressed = false;
    }
}

void updateTemperature(float& temperature, float& targetTemperature, bool isOn, bool sleepMode, double currentTime, double sleepStartTime, float deltaTime)
{
    if (sleepMode && isOn)
    {
        double sleepElapsed = currentTime - sleepStartTime;
        if (sleepElapsed >= 10.0)
        {
            return;
        }
        else
        {
            targetTemperature = 25.0f;
            if (temperature < 25.0f)
            {
                temperature += 0.3f * deltaTime;
                if (temperature > 25.0f)
                    temperature = 25.0f;
            }
        }
    }
    else if (isOn)
    {
        if (temperature > targetTemperature)
        {
            temperature -= 0.5f * deltaTime;
            if (temperature < targetTemperature)
                temperature = targetTemperature;
        }
        else if (temperature < targetTemperature)
        {
            temperature += 0.5f * deltaTime;
            if (temperature > targetTemperature)
                temperature = targetTemperature;
        }
        
        if (temperature < 18.0f)
            temperature = 18.0f;
    }
    else
    {
        temperature += 0.5f * deltaTime;
        if (temperature > 25.0f)
            temperature = 25.0f;
    }
}

float calculateBodyColor(float temperature, float& r, float& g, float& b)
{
    float t = (temperature - 18.0f) / (25.0f - 18.0f);
    if (t < 0.0f) t = 0.0f;
    if (t > 1.0f) t = 1.0f;
    r = 0.8f + t * 0.2f;
    g = 0.85f + t * 0.15f;
    b = 0.95f + t * 0.05f;
    return t;
}

float calculateRotationSpeed(bool isOn, bool sleepMode, float temperature, double currentTime, double sleepStartTime)
{
    if (isOn && !sleepMode)
    {
        float speed = (30.0f - temperature) / 12.0f * 5.0f;
        if (speed < 1.0f) speed = 1.0f;
        if (speed > 5.0f) speed = 5.0f;
        return speed;
    }
    else if (isOn && sleepMode)
    {
        double sleepElapsed = currentTime - sleepStartTime;
        float sleepProgress = (float)(sleepElapsed / 10.0);
        if (sleepProgress > 1.0f) sleepProgress = 1.0f;
        float baseSpeed = (30.0f - temperature) / 12.0f * 5.0f;
        if (baseSpeed < 1.0f) baseSpeed = 1.0f;
        if (baseSpeed > 5.0f) baseSpeed = 5.0f;
        return baseSpeed * (1.0f - sleepProgress);
    }
    return 0.0f;
}

GLFWwindow* initializeWindow()
{
    glfwInit();
    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);

#ifdef __APPLE__
    glfwWindowHint(GLFW_OPENGL_FORWARD_COMPAT, GL_TRUE);
#endif

    GLFWmonitor* monitor = glfwGetPrimaryMonitor();
    const GLFWvidmode* mode = glfwGetVideoMode(monitor);
    
    GLFWwindow* window = glfwCreateWindow(mode->width, mode->height, "OpenGL 3.3 Starter", monitor, NULL);
    if (window == NULL)
    {
        std::cout << "Greška: Neuspešno kreiranje GLFW prozora" << std::endl;
        glfwTerminate();
        return NULL;
    }
    glfwMakeContextCurrent(window);
    glfwSetFramebufferSizeCallback(window, framebuffer_size_callback);

    if (!gladLoadGLLoader((GLADloadproc)glfwGetProcAddress))
    {
        std::cout << "Greška: Neuspešna inicijalizacija GLAD" << std::endl;
        return NULL;
    }

    glViewport(0, 0, mode->width, mode->height);
    return window;
}

int main()
{
    GLFWwindow* window = initializeWindow();
    if (window == NULL)
        return -1;

    glActiveTexture = (PFNGLACTIVETEXTUREPROC)glfwGetProcAddress("glActiveTexture");
    glBindTexture = (PFNGLBINDTEXTUREPROC)glfwGetProcAddress("glBindTexture");
    glGenTextures = (PFNGLGENTEXTURESPROC)glfwGetProcAddress("glGenTextures");
    glTexImage2D = (PFNGLTEXIMAGE2DPROC)glfwGetProcAddress("glTexImage2D");
    glTexParameteri = (PFNGLTEXPARAMETERIPROC)glfwGetProcAddress("glTexParameteri");
    glDeleteTextures = (PFNGLDELETETEXTURESPROC)glfwGetProcAddress("glDeleteTextures");
    glEnable = (PFNGLENABLEPROC)glfwGetProcAddress("glEnable");
    glDisable = (PFNGLDISABLEPROC)glfwGetProcAddress("glDisable");
    glBlendFunc = (PFNGLBLENDFUNCPROC)glfwGetProcAddress("glBlendFunc");

    int width, height;
    glfwGetFramebufferSize(window, &width, &height);

    GLFWimage cursorImage;
    int cursorWidth, cursorHeight, channels;
    unsigned char* cursorData = stbi_load("../assets/remote.png", &cursorWidth, &cursorHeight, &channels, 4);
    if (!cursorData)
    {
        cursorData = stbi_load("assets/remote.png", &cursorWidth, &cursorHeight, &channels, 4);
    }
    if (cursorData)
    {
        std::cout << "Cursor slika učitana: " << cursorWidth << "x" << cursorHeight << std::endl;
        cursorImage.width = cursorWidth;
        cursorImage.height = cursorHeight;
        cursorImage.pixels = cursorData;
        GLFWcursor* cursor = glfwCreateCursor(&cursorImage, 0, 0);
        if (cursor)
        {
            glfwSetCursor(window, cursor);
            std::cout << "Cursor postavljen uspešno" << std::endl;
        }
        else
        {
            std::cout << "Greška: Neuspešno kreiranje kursora" << std::endl;
        }
        stbi_image_free(cursorData);
    }
    else
    {
        std::cout << "Greška: Neuspešno učitavanje assets/remote.png" << std::endl;
    }

    glfwSetMouseButtonCallback(window, mouseButtonCallback);

    GLuint shaderProgram = createShaderProgram();

    int digitsWidth, digitsHeight, digitsChannels;
    unsigned char* digitsData = stbi_load("../assets/digits.png", &digitsWidth, &digitsHeight, &digitsChannels, 4);
    if (!digitsData)
        digitsData = stbi_load("assets/digits.png", &digitsWidth, &digitsHeight, &digitsChannels, 4);
    
    GLuint digitsTexture = 0;
    if (digitsData)
    {
        glGenTextures(1, &digitsTexture);
        glBindTexture(GL_TEXTURE_2D, digitsTexture);
        glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, digitsWidth, digitsHeight, 0, GL_RGBA, GL_UNSIGNED_BYTE, digitsData);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
        stbi_image_free(digitsData);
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

    int studentInfoWidth = 256;
    int studentInfoHeight = 64;
    unsigned char* studentInfoData = new unsigned char[studentInfoWidth * studentInfoHeight * 4];
    for (int i = 0; i < studentInfoWidth * studentInfoHeight; i++)
    {
        studentInfoData[i * 4 + 0] = 0;
        studentInfoData[i * 4 + 1] = 0;
        studentInfoData[i * 4 + 2] = 0;
        studentInfoData[i * 4 + 3] = 180;
    }
    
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
    
    auto drawChar = [&](char c, int x, int y) {
        if (c < 0 || c >= 128) return;
        for (int cy = 0; cy < 8; cy++)
        {
            for (int cx = 0; cx < 8; cx++)
            {
                if (font8x8[c][cy] & (1 << (7 - cx)))
                {
                    int px = x + cx;
                    int py_flipped = studentInfoHeight - 1 - (y + cy);
                    if (px >= 0 && px < studentInfoWidth && py_flipped >= 0 && py_flipped < studentInfoHeight)
                    {
                        int idx = (py_flipped * studentInfoWidth + px) * 4;
                        studentInfoData[idx + 0] = 255;
                        studentInfoData[idx + 1] = 255;
                        studentInfoData[idx + 2] = 255;
                        studentInfoData[idx + 3] = 255;
                    }
                }
            }
        }
    };
    
    const char* line1 = "Andrej Popadic";
    const char* line2 = "RA-145-2021";
    int startX = 8;
    int startY1 = studentInfoHeight - 20;
    int startY2 = studentInfoHeight - 48;
    int charWidth = 9;
    
    for (int i = 0; line1[i] != '\0'; i++)
    {
        char c = line1[i];
        if (c >= 'a' && c <= 'z') c = c - 'a' + 'A';
        drawChar(c, startX + i * charWidth, startY1);
    }
    
    for (int i = 0; line2[i] != '\0'; i++)
    {
        drawChar(line2[i], startX + i * charWidth, startY2);
    }
    GLuint studentInfoTexture = 0;
    glGenTextures(1, &studentInfoTexture);
    glBindTexture(GL_TEXTURE_2D, studentInfoTexture);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, studentInfoWidth, studentInfoHeight, 0, GL_RGBA, GL_UNSIGNED_BYTE, studentInfoData);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    delete[] studentInfoData;
    
    Rectangle bodyRect = createRectangle(0.0f, 0.0f, 0.8f, 0.3f);
    Rectangle ventRect = createRectangle(0.0f, -0.25f, 0.7f, 0.08f);
    Circle fanCircle = createCircle(-0.3f, 0.0f, 0.08f, 32);
    FanLines fanLines = createFanLines(-0.3f, 0.0f, 0.08f, 4);
    Rectangle studentInfoRect = createRectangle(-0.85f, -0.9f, 0.25f, 0.1f);
    Circle ledIndicator = createCircle(0.35f, 0.12f, 0.02f, 16);
    Rectangle basinRect = createRectangle(0.0f, -0.55f, 0.9f, 0.5f);
    Rectangle waterRect = createRectangle(0.0f, -0.8f, 0.9f, 0.0f);
    Rectangle screen1Rect = createRectangle(0.2f, 0.05f, 0.06f, 0.05f);
    Rectangle screen2Rect = createRectangle(0.28f, 0.05f, 0.06f, 0.05f);
    Rectangle screen3Rect = createRectangle(0.36f, 0.05f, 0.06f, 0.05f);

    GLuint uiVAO, uiVBO;
    glGenVertexArrays(1, &uiVAO);
    glGenBuffers(1, &uiVBO);
    glBindVertexArray(uiVAO);
    glBindBuffer(GL_ARRAY_BUFFER, uiVBO);
    glBufferData(GL_ARRAY_BUFFER, 16 * sizeof(float), nullptr, GL_DYNAMIC_DRAW);
    glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, 4 * sizeof(float), (void*)0);
    glEnableVertexAttribArray(0);
    glVertexAttribPointer(1, 2, GL_FLOAT, GL_FALSE, 4 * sizeof(float), (void*)(2 * sizeof(float)));
    glEnableVertexAttribArray(1);
    glBindBuffer(GL_ARRAY_BUFFER, 0);
    glBindVertexArray(0);

    bool isOn = false;
    bool sleepMode = false;
    float temperature = 25.0f;
    float targetTemperature = 25.0f;
    double lastTime = glfwGetTime();
    double sleepStartTime = 0.0;

    float ledPosX = 0.35f;
    float ledPosY = 0.12f;
    float ledRadius = 0.02f;
    
    float ventOpenProgress = 0.0f;
    double lastParticleSpawn = 0.0;
    bool upKeyPressed = false;
    bool downKeyPressed = false;

    while (!glfwWindowShouldClose(window))
    {
        auto frameStart = std::chrono::high_resolution_clock::now();

        if (glfwGetKey(window, GLFW_KEY_ESCAPE) == GLFW_PRESS)
            glfwSetWindowShouldClose(window, true);

        processInput(window, targetTemperature, sleepMode, sleepStartTime, isOn, upKeyPressed, downKeyPressed);

        glfwGetCursorPos(window, &mouseX, &mouseY);
        int fbWidth, fbHeight;
        glfwGetFramebufferSize(window, &fbWidth, &fbHeight);
        float ndcX = (float)(mouseX / fbWidth) * 2.0f - 1.0f;
        float ndcY = 1.0f - (float)(mouseY / fbHeight) * 2.0f;

        if (mousePressed)
        {
            float dx = ndcX - ledPosX;
            float dy = ndcY - ledPosY;
            if (dx * dx + dy * dy < ledRadius * ledRadius && !basinFull)
            {
                isOn = !isOn;
            }
            mousePressed = false;
        }

        double currentTime = glfwGetTime();
        float deltaTime = (float)(currentTime - lastTime);
        lastTime = currentTime;

        if (rippleAmplitude > 0.001f)
        {
            rippleTimer += deltaTime;
            rippleAmplitude *= expf(-deltaTime * 2.0f);
            if (rippleAmplitude < 0.001f)
            {
                rippleAmplitude = 0.0f;
                rippleTimer = 1000.0f;
            }
        }

        if (isOn && !basinFull && currentTime - lastDropTime >= 0.5)
        {
            Drop newDrop;
            newDrop.posX = 0.0f;
            newDrop.posY = -0.25f - 0.04f;
            newDrop.velX = 0.0f;
            newDrop.velY = 0.0f;
            drops.push_back(newDrop);
            lastDropTime = currentTime;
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

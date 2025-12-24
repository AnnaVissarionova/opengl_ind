#include "shader.h"
#include <iostream>

bool Shader::compile(const char* vert, const char* frag) {
    GLuint vs = glCreateShader(GL_VERTEX_SHADER);
    glShaderSource(vs, 1, &vert, NULL);
    glCompileShader(vs);
    int ok; char log[512];
    glGetShaderiv(vs, GL_COMPILE_STATUS, &ok);
    if (!ok) { glGetShaderInfoLog(vs, 512, NULL, log); std::cerr << "VS: " << log << std::endl; return false; }
    
    GLuint fs = glCreateShader(GL_FRAGMENT_SHADER);
    glShaderSource(fs, 1, &frag, NULL);
    glCompileShader(fs);
    glGetShaderiv(fs, GL_COMPILE_STATUS, &ok);
    if (!ok) { glGetShaderInfoLog(fs, 512, NULL, log); std::cerr << "FS: " << log << std::endl; return false; }
    
    id = glCreateProgram();
    glAttachShader(id, vs);
    glAttachShader(id, fs);
    glLinkProgram(id);
    glGetProgramiv(id, GL_LINK_STATUS, &ok);
    if (!ok) { glGetProgramInfoLog(id, 512, NULL, log); std::cerr << "Link: " << log << std::endl; return false; }
    
    glDeleteShader(vs);
    glDeleteShader(fs);
    return true;
}

const char* vertexShaderSrc = R"(
#version 330 core
layout(location = 0) in vec3 aPos;
layout(location = 1) in vec3 aNormal;
layout(location = 2) in vec2 aTexCoord;

out vec3 FragPos;
out vec3 Normal;
out vec2 TexCoord;

uniform mat4 model;
uniform mat4 view;
uniform mat4 projection;

void main() {
    FragPos = vec3(model * vec4(aPos, 1.0));
    Normal = mat3(transpose(inverse(model))) * aNormal;
    TexCoord = aTexCoord;
    gl_Position = projection * view * vec4(FragPos, 1.0);
}
)";

const char* instancedVertexShaderSrc = R"(
#version 330 core
layout(location = 0) in vec3 aPos;
layout(location = 1) in vec3 aNormal;
layout(location = 2) in vec2 aTexCoord;
layout(location = 3) in mat4 instanceMatrix;

out vec3 FragPos;
out vec3 Normal;
out vec2 TexCoord;

uniform mat4 view;
uniform mat4 projection;

void main() {
    FragPos = vec3(instanceMatrix * vec4(aPos, 1.0));
    Normal = mat3(transpose(inverse(instanceMatrix))) * aNormal;
    TexCoord = aTexCoord;
    gl_Position = projection * view * vec4(FragPos, 1.0);
}
)";

const char* fragmentShaderSrc = R"(
#version 330 core
out vec4 FragColor;

in vec3 FragPos;
in vec3 Normal;
in vec2 TexCoord;

uniform sampler2D tex;
uniform vec3 viewPos;
uniform vec3 objectColor;
uniform bool useTexture;

// Directional light
uniform vec3 dirLightDir;
uniform vec3 dirLightColor;
uniform float dirLightIntensity;

// Point lights
#define MAX_LIGHTS 32
uniform int numPointLights;
uniform vec3 pointLightPos[MAX_LIGHTS];
uniform vec3 pointLightColor[MAX_LIGHTS];
uniform float pointLightIntensity[MAX_LIGHTS];
uniform float pointLightRadius[MAX_LIGHTS];

uniform vec3 ambient;

void main() {
    vec3 norm = normalize(Normal);
    vec3 viewDir = normalize(viewPos - FragPos);
    
    vec3 baseColor = useTexture ? texture(tex, TexCoord).rgb : objectColor;
    
    // Ambient
    vec3 result = ambient * baseColor;
    
    // Directional light
    vec3 lightDir = normalize(-dirLightDir);
    float diff = max(dot(norm, lightDir), 0.0);
    result += dirLightColor * diff * baseColor * dirLightIntensity;
    
    // Point lights
    for (int i = 0; i < numPointLights && i < MAX_LIGHTS; i++) {
        vec3 pDir = normalize(pointLightPos[i] - FragPos);
        float dist = length(pointLightPos[i] - FragPos);
        float atten = 1.0 / (1.0 + 0.09 * dist + 0.032 * dist * dist);
        atten *= clamp(1.0 - dist / pointLightRadius[i], 0.0, 1.0);
        float pDiff = max(dot(norm, pDir), 0.0);
        result += pointLightColor[i] * pDiff * baseColor * pointLightIntensity[i] * atten;
    }
    
    FragColor = vec4(result, 1.0);
}
)";

const char* targetFragmentShaderSrc = R"(
#version 330 core
out vec4 FragColor;

in vec3 FragPos;
in vec3 Normal;
in vec2 TexCoord;

uniform float time;
uniform vec3 viewPos;
uniform vec3 dirLightDir;
uniform vec3 dirLightColor;
uniform float dirLightIntensity;
uniform vec3 ambient;

#define MAX_LIGHTS 32
uniform int numPointLights;
uniform vec3 pointLightPos[MAX_LIGHTS];
uniform vec3 pointLightColor[MAX_LIGHTS];
uniform float pointLightIntensity[MAX_LIGHTS];
uniform float pointLightRadius[MAX_LIGHTS];

void main() {
    // Круглая мишень - отсечь все за пределами круга
    vec2 centered = TexCoord - vec2(0.5);
    float dist = length(centered) * 2.0;
    
    // Отсечь пиксели за пределами круга
    if (dist > 1.0) {
        discard;
    }
    
    // Круги сходятся
    float pattern = mod(dist * 6.0 + time * 2.0, 1.0);
    
    
    // Красные кольца с затуханием между ними
    float ringIntensity = smoothstep(0.0, 0.3, pattern) * (1.0 - smoothstep(0.5, 0.8, pattern));
    
    if (ringIntensity < 0.1) {
        discard;
    }
    
    vec3 baseColor = vec3(0.95, 0.1, 0.1);
    
    // Lighting
    vec3 norm = normalize(Normal);
    vec3 lightDir = normalize(-dirLightDir);
    float diff = max(dot(norm, lightDir), 0.0);
    vec3 result = ambient * baseColor + dirLightColor * diff * baseColor * dirLightIntensity;
    
    for (int i = 0; i < numPointLights && i < MAX_LIGHTS; i++) {
        vec3 pDir = normalize(pointLightPos[i] - FragPos);
        float d = length(pointLightPos[i] - FragPos);
        float atten = clamp(1.0 - d / pointLightRadius[i], 0.0, 1.0) / (1.0 + 0.09 * d);
        result += pointLightColor[i] * max(dot(norm, pDir), 0.0) * baseColor * pointLightIntensity[i] * atten;
    }
    
    float alpha = ringIntensity;
    FragColor = vec4(result, alpha);
}
)";

const char* groundShaderSrc = R"(
    #version 330 core
out vec4 FragColor;

in vec3 FragPos;
in vec3 Normal;
in vec2 TexCoord;

uniform sampler2D grassTex;
uniform sampler2D roadTex;
uniform vec3 viewPos;
uniform vec3 objectColor;
uniform bool useTexture;

// Directional light
uniform vec3 dirLightDir;
uniform vec3 dirLightColor;
uniform float dirLightIntensity;

// Point lights
#define MAX_LIGHTS 32
uniform int numPointLights;
uniform vec3 pointLightPos[MAX_LIGHTS];
uniform vec3 pointLightColor[MAX_LIGHTS];
uniform float pointLightIntensity[MAX_LIGHTS];
uniform float pointLightRadius[MAX_LIGHTS];

uniform vec3 ambient;

void main() {
    vec3 norm = normalize(Normal);
    vec3 viewDir = normalize(viewPos - FragPos);
    
    // Выбор текстуры с помощью mix (линейная интерполяция)
    float isGrass = (norm.x > 0.5) ? 1.0 : 0.0;
    vec3 grassColor = texture(grassTex, TexCoord).rgb;
    vec3 roadColor = texture(roadTex, TexCoord).rgb;
    
    // Смешиваем цвета на основе isGrass
    vec3 baseColor = mix(roadColor, grassColor, isGrass);
    
    // Ambient
    vec3 result = ambient * baseColor;
    
    // Directional light
    vec3 lightDir = normalize(-dirLightDir);
    float diff = max(dot(norm, lightDir), 0.0);
    result += dirLightColor * diff * baseColor * dirLightIntensity;
    
    // Point lights
    for (int i = 0; i < numPointLights && i < MAX_LIGHTS; i++) {
        vec3 pDir = normalize(pointLightPos[i] - FragPos);
        float dist = length(pointLightPos[i] - FragPos);
        float atten = 1.0 / (1.0 + 0.09 * dist + 0.032 * dist * dist);
        atten *= clamp(1.0 - dist / pointLightRadius[i], 0.0, 1.0);
        float pDiff = max(dot(norm, pDir), 0.0);
        result += pointLightColor[i] * pDiff * baseColor * pointLightIntensity[i] * atten;
    }
    
    FragColor = vec4(result, 1.0);
}
)";

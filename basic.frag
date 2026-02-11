#version 330 core
out vec4 FragColor;

in vec2 TexCoord;
in vec3 Normal;
in vec3 FragPos;

uniform sampler2D uTex;
uniform vec4 uColor;
uniform int useTex; 
uniform bool uUseLighting; 

struct PointLight {
    vec3 position;
    vec3 color;
    float constant;
    float linear;
    float quadratic;
};

#define MAX_POINT_LIGHTS 32
uniform PointLight pointLights[MAX_POINT_LIGHTS];
uniform int numPointLights;

uniform vec3 uSunPos;
uniform vec3 uSunColor;
uniform vec3 uViewPos;

vec3 CalcPointLight(PointLight light, vec3 normal, vec3 fragPos, vec3 viewDir, vec3 objColor) {
    vec3 lightDir = normalize(light.position - fragPos);
    float diff = max(dot(normal, lightDir), 0.0);
    vec3 reflectDir = reflect(-lightDir, normal);
    float spec = pow(max(dot(viewDir, reflectDir), 0.0), 32);
    
    float distance = length(light.position - fragPos);
    float attenuation = 1.0 / (light.constant + light.linear * distance + light.quadratic * distance * distance);    
    
    vec3 diffuse = light.color * diff * attenuation;
    vec3 specular = light.color * spec * attenuation * 0.5;
    return (diffuse + specular) * objColor;
}

void main() {
    vec4 texColor = (useTex == 1) ? texture(uTex, TexCoord) : uColor;
    if(texColor.a < 0.1) discard;
    vec3 objColor = texColor.rgb;

    if(uUseLighting) {
        vec3 norm = normalize(Normal);
        vec3 viewDir = normalize(uViewPos - FragPos);
        
        // SUNCE
        vec3 lightDir = normalize(uSunPos - FragPos);
        float diff = max(dot(norm, lightDir), 0.0);
        
        vec3 ambient = 0.6 * uSunColor * objColor; 
        vec3 diffuse = (diff * 1.5) * uSunColor * objColor;
        
        vec3 reflectDir = reflect(-lightDir, norm);
        float spec = pow(max(dot(viewDir, reflectDir), 0.0), 32);
        vec3 specular = 0.5 * spec * uSunColor;

        vec3 result = ambient + diffuse + specular;

        // CIODE
        for(int i = 0; i < numPointLights; i++) {
            result += CalcPointLight(pointLights[i], norm, FragPos, viewDir, objColor);
        }

        FragColor = vec4(result, texColor.a);
    } else {
        FragColor = texColor; 
    }
}
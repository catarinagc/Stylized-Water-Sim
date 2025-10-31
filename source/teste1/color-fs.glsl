#version 330 core
precision highp float;
in vec4 exColor;
in vec3 exNormal;
out vec4 outColor;
//uniform samplerCube textCubeMap;

int toonLevels = 13;
float toonScaleFactor = 1.0/ toonLevels;
vec3 lightDirection = vec3(0.4, 1.0, 0.0);
vec3 lightColor = vec3(1.0, 1.0, 1.0);
vec3 ambientColor = vec3(0.2, 0.2, 0.2);

void main(void){

    vec3 N = normalize(exNormal);
    
    vec3 lightDir = normalize(lightDirection);
    float intensity = dot(N, lightDir);

    float quantizedDiffuse = floor(intensity / toonScaleFactor) * toonScaleFactor;

    vec3 toonShadedColor = quantizedDiffuse * lightColor + ambientColor;
    
    vec3 finalColor = toonShadedColor * exColor.rgb;
    
    outColor = vec4(finalColor, exColor.a);
}


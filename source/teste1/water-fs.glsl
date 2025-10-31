#version 330 core

precision highp float;

out vec4 FragColor;

in vec3 Normal;
in vec3 Position;
in vec2 exTexcoord;
in mat3 TBN;
in vec4 exColor;

uniform mat4 ModelMatrix;
uniform vec3 cameraPos;
uniform sampler2D normalMap;
uniform samplerCube currentSceneNormalMap;
uniform float time;
uniform bool activeNormalMap;
uniform bool isIslandActive;

uniform Camera {
   mat4 ViewMatrix;
   mat4 ProjectionMatrix;
};

bool isY = false;

void main(void) {

	vec2 movingTexcoord = exTexcoord + vec2(-sin(time) * 0.001, sin(time)*0.003);

	vec3 NormalC = texture(normalMap, movingTexcoord).rgb; // [0,1]
	NormalC = NormalC * 2.0 - 1.0;   //[-1,1]
	NormalC = normalize(TBN * NormalC);

	vec3 newNormal;
	if(abs(dot(Normal, vec3(0.0, 1.0, 0.0)) - 1.0) < 1e-5){
		isY = true;
		if(activeNormalMap)
			newNormal = NormalC;
		else
			newNormal = Normal;
	}else
		newNormal = Normal;

	newNormal = normalize(newNormal);

	
    mat4 inverseModelViewM = inverse(ViewMatrix * ModelMatrix);
	vec3 cameraPosition = vec3(inverseModelViewM[3]/inverseModelViewM[3][3]);

	vec3 I = normalize(cameraPosition - Position);

    // Fresnel factor using Schlick's approximation
	float cosTheta = dot(I, newNormal);
    float F0 = 0.02; //value for water
	float fresnel = F0 + (1.0 - F0) * pow(1.0 - cosTheta, 5.0);

	vec3 R = reflect(-I, newNormal);

	vec4 reflectColor = vec4(texture(currentSceneNormalMap, R).rgb, 1.0);

	float ratio;
	if(isIslandActive)
		ratio = 0.9;
	else
		ratio = 0.9;

	R = refract(-I, newNormal, ratio);

	vec4 refractColor = vec4(texture(currentSceneNormalMap, R).rgb, 1.0);

	vec4 finalColor;

	if(isY){
		finalColor = vec4(mix(refractColor.rgb, reflectColor.rgb, fresnel),1.0);
		finalColor = mix(finalColor, vec4(exColor.r, exColor.g, exColor.b, 1.0), 0.1);
	}else{
		if(isIslandActive)
			finalColor = vec4(exColor.r, exColor.g, exColor.b,0.6);
		else{
			finalColor = vec4(mix(refractColor.rgb, reflectColor.rgb, fresnel),1.0);
			finalColor = mix(finalColor, vec4(exColor.r, exColor.g, exColor.b, 1.0), 0.1);
		}
	}
	
	FragColor = finalColor;
}

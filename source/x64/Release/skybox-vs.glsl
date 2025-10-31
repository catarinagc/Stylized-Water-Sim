#version 330 core

precision highp float;

in vec4 inPosition;

uniform vec4 ColorVecId;
uniform samplerCube textCubeMap;
uniform mat4 ModelMatrix;

out vec3 exPosition;
out vec2 exTexcoord;
out vec3 exNormal;

uniform Camera {
    mat4 ViewMatrix;
    mat4 ProjectionMatrix;
};

void main(void)
{
	exPosition = vec3(inPosition.x,inPosition.y,inPosition.z);;

	mat4 newViewMatrix = mat4(mat3(ViewMatrix)); //removes translation
	vec4 ccPosition = ProjectionMatrix * newViewMatrix * ModelMatrix  * vec4(inPosition.x, inPosition.y, inPosition.z, 1.0);
	//exColor = ColorVecId;
	gl_Position = ccPosition.xyww;
}

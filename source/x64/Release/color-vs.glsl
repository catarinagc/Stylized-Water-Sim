#version 330 core
precision highp float;
in vec4 inPosition;
//in vec4 inColor;
in vec3 inNormal;
out vec3 exNormal;
out vec4 exColor;
uniform vec4 ColorVecId;
uniform mat4 ModelMatrix;

uniform Camera {
   mat4 ViewMatrix;
   mat4 ProjectionMatrix;
};

void main(void) {
  gl_Position = ProjectionMatrix * ViewMatrix * ModelMatrix * inPosition;
  exColor = ColorVecId;
  exNormal = inNormal;
}

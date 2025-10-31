#version 330 core

precision highp float;

in vec4 inPosition;
in vec3 inNormal;
in vec3 inTangent;
in vec2 inTexcoord;

out vec2 exTexcoord;
out vec3 Normal;
out vec3 Position;
out vec4 exColor;
out mat3 TBN;

uniform mat4 ModelMatrix;
uniform vec4 ColorVecId;

uniform Camera {
   mat4 ViewMatrix;
   mat4 ProjectionMatrix;
};

void main()
{
    Normal = mat3(transpose(inverse(ModelMatrix))) * inNormal;
    Normal = normalize(Normal);
    Position = vec3(ModelMatrix * inPosition);
    exColor = ColorVecId;
    exTexcoord = inTexcoord;
    vec3 T = normalize(vec3(ModelMatrix * vec4(inTangent,0.0)));
    vec3 B = cross(Normal, T);
    B = normalize(B);
    TBN = mat3(T, B, Normal);

    gl_Position = ProjectionMatrix * ViewMatrix * vec4(Position, 1.0);
}  



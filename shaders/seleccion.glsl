#shader vertex
#version 330 core
layout(location = 0) in vec3 a_pos;
layout(location = 3) in vec4 a_joints;
layout(location = 4) in vec4 a_pesos;

uniform mat4 u_mvp;
uniform int u_skinning;
uniform mat4 u_huesos[128];

flat out int v_vertice;

void main()
{
  vec4 p = vec4(a_pos, 1.0);
  if (u_skinning == 1)
  {
    ivec4 j = ivec4(a_joints + vec4(0.5));
    p = (a_pesos.x * u_huesos[j.x] + a_pesos.y * u_huesos[j.y] +
         a_pesos.z * u_huesos[j.z] + a_pesos.w * u_huesos[j.w]) * p;
  }
  v_vertice = gl_VertexID;
  gl_Position = u_mvp * p;
}

//====================================================================

#shader fragment
#version 330 core
flat in int v_vertice;
uniform int u_id;
out uvec2 salida;

void main() { salida = uvec2(u_id, v_vertice); }
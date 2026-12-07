#shader vertex
#version 330 core
layout(location = 0) in vec3 a_pos;
layout(location = 1) in vec2 a_uv;

uniform mat4 u_mvp;
out vec2 v_uv;

void main()
{
  v_uv = a_uv;
  gl_Position = u_mvp * vec4(a_pos, 1.0);
}

//--------------------------------------------------------------------------------

#shader fragment
#version 330 core
in vec2 v_uv;
out vec4 FragColor;

uniform sampler2D u_atlas;
uniform vec4 u_color;
uniform float u_rango_px;   // el -pxrange con que generaste el atlas

float mediana(vec3 m)
{
  return max(min(m.r, m.g), min(max(m.r, m.g), m.b));
}

void main()
{
  float distancia = mediana(texture(u_atlas, v_uv).rgb);

  // Cuántos píxeles de PANTALLA abarca el rango del atlas (mantiene el borde nítido a cualquier tamaño)
  vec2 rango_uv = vec2(u_rango_px) / vec2(textureSize(u_atlas, 0));
  vec2 tam_pantalla = 1.0 / fwidth(v_uv);
  float rango_pantalla = max(0.5 * dot(rango_uv, tam_pantalla), 1.0);

  float alfa = clamp(rango_pantalla * (distancia - 0.5) + 0.5, 0.0, 1.0);
  if (alfa < 0.01) discard;
  
  FragColor = vec4(pow(u_color.rgb, vec3(1.0 / 2.2)), u_color.a * alfa);
}
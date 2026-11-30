#shader vertex
#version 330 core

layout (location = 0) in vec3 a_pos;
layout (location = 1) in vec3 a_normal;
layout (location = 2) in vec2 a_uv;

uniform mat4 u_mvp;      // proyeccion * vista * modelo
uniform mat3 u_normal;   // matriz para transformar normales (la calcula la CPU)

out vec3 v_normal;
out vec2 v_uv;

void main()
{
    v_normal = u_normal * a_normal;   // se normaliza en el fragment, despues de interpolar
    v_uv = a_uv;
    gl_Position = u_mvp * vec4(a_pos, 1.0);
}


//=============================================================================================================

#shader fragment
#version 330 core

in vec3 v_normal;
in vec2 v_uv;

// REGLA: todos los colores del material son LINEALES (igual que glTF).
uniform vec4  u_color;           // color base (multiplica a la textura)
uniform vec3  u_emisivo;         // luz propia (multiplica a la textura emisiva)
uniform float u_corte_alfa;      // por debajo de este alfa el pixel se descarta (0 = nunca)
uniform float u_mezcla;          // 1 = el alfa se mezcla con el fondo, 0 = el pixel queda opaco
uniform vec3  u_luz_dir;         // direccion hacia la luz

uniform sampler2D u_textura;           // color: sRGB, la GPU ya la entrega en lineal
uniform sampler2D u_textura_emisiva;   // emisiva: sRGB, igual

out vec4 FragColor;

void main()
{
    vec4 base = u_color * texture(u_textura, v_uv);

    // Transparencia
    if (base.a < u_corte_alfa) discard;
    float alfa = mix(1.0, base.a, u_mezcla);

    // Iluminacion. Si se ve la cara trasera, la normal se invierte
    // para que el interior del modelo no quede a oscuras.
    vec3 n = normalize(v_normal);
    if (!gl_FrontFacing) n = -n;

    float difusa = max(dot(n, normalize(u_luz_dir)), 0.0);
    float ambiente = 0.15;

    vec3 rgb = base.rgb * (ambiente + difusa);

    // El emisivo se suma sin depender de la luz
    rgb += u_emisivo * texture(u_textura_emisiva, v_uv).rgb;

    // De lineal a sRGB para mostrar en pantalla (no uses GL_FRAMEBUFFER_SRGB: duplicaria esta conversion)
    FragColor = vec4(pow(rgb, vec3(1.0 / 2.2)), alfa);
}

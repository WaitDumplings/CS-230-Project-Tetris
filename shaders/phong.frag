#version 330 core

in vec3 FragPos;
out vec4 FragColor;

uniform vec4 uColor;
uniform vec3 uNormal;
uniform vec3 uLightPos;
uniform vec3 uViewPos;
uniform float uLightIntensity;
uniform float uAmbientStrength;
uniform float uSpecularStrength;
uniform float uShininess;

void main() {
    vec3 baseColor = uColor.rgb;
    vec3 N = normalize(uNormal);
    vec3 L = normalize(uLightPos - FragPos);
    vec3 V = normalize(uViewPos - FragPos);
    vec3 R = reflect(-L, N);

    float diff = max(dot(N, L), 0.0);
    float spec = 0.0;
    if (diff > 0.0) {
        spec = pow(max(dot(V, R), 0.0), uShininess);
    }

    vec3 ambient  = uAmbientStrength * baseColor;
    vec3 diffuse  = diff * baseColor * uLightIntensity;
    vec3 specular = uSpecularStrength * spec * vec3(1.0);

    vec3 finalColor = ambient + diffuse + specular;
    FragColor = vec4(finalColor, uColor.a);
}

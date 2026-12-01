/* compat_glfw.c - só para a versão web (emscripten antigo do Ubuntu)
 *
 * A raylib 5.5 chama glfwSetWindowContentScaleCallback, que avisa quando o
 * zoom da tela muda. O GLFW do emscripten 3.1.6 ainda não tem essa função,
 * então aqui vai uma versão vazia: o jogo funciona igual, só não é avisado
 * dessa mudança de zoom. Não é usado nas versões de Windows e Linux. */
#include <stddef.h>

typedef void (*CallbackEscala)(void *janela, float x, float y);

CallbackEscala glfwSetWindowContentScaleCallback(void *janela, CallbackEscala callback) {
    (void) janela;
    (void) callback;
    return NULL;
}

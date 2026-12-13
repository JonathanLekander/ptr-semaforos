#include <cstdint>
#include <cstdio>

#include "../src/ciclo.h"

static int g_failed = 0;

static void expect_true(const char* name, bool cond) {
  if (!cond) {
    std::printf("FAIL: %s\n", name);
    g_failed++;
  } else {
    std::printf("PASS: %s\n", name);
  }
}

static void expect_eq_u32(const char* name, uint32_t got, uint32_t want) {
  if (got != want) {
    std::printf("FAIL: %s (got %lu want %lu)\n", name,
                (unsigned long)got, (unsigned long)want);
    g_failed++;
  } else {
    std::printf("PASS: %s\n", name);
  }
}

static void expect_fase(const char* name, const Ciclo& c, CicloFase want) {
  if (c.fase != want) {
    std::printf("FAIL: %s (fase %d want %d)\n", name, (int)c.fase, (int)want);
    g_failed++;
  } else {
    std::printf("PASS: %s\n", name);
  }
}

static void expect_luces(const char* name, const Ciclo& c, CicloLuz a, CicloLuz b) {
  const CicloLuz ga = ciclo_luz_a(&c);
  const CicloLuz gb = ciclo_luz_b(&c);
  if (ga != a || gb != b) {
    std::printf("FAIL: %s (A=%d B=%d want A=%d B=%d)\n", name,
                (int)ga, (int)gb, (int)a, (int)b);
    g_failed++;
  } else {
    std::printf("PASS: %s\n", name);
  }
}

// La sirena se detecta en el carril A (es lo que probaban los tests originales).
static void avanzar(Ciclo* c, uint32_t dt, bool patron, bool sirena) {
  ciclo_avanzar(c, dt, patron, false, sirena);
}

// NUEVO: la sirena se detecta en el carril B.
static void avanzar_b(Ciclo* c, uint32_t dt, bool patron, bool sirena) {
  ciclo_avanzar(c, dt, false, patron, sirena);
}

static void expect_carril(const char* name, const Ciclo& c, CicloCarril want) {
  if (c.carril != want) {
    std::printf("FAIL: %s (carril %d want %d)\n", name, (int)c.carril, (int)want);
    g_failed++;
  } else {
    std::printf("PASS: %s\n", name);
  }
}

int main() {
  // --- Ciclo normal completo ---
  {
    Ciclo c;
    ciclo_init(&c);
    expect_fase("init A verde", c, CICLO_A_VERDE);
    expect_luces("init luces", c, CICLO_VERDE, CICLO_ROJO);
    expect_eq_u32("init 5s", c.restante_ms, CICLO_VERDE_MS);

    avanzar(&c, CICLO_VERDE_MS, false, false);
    expect_fase("tras 5s A amarillo", c, CICLO_A_AMARILLO);
    expect_luces("A amarillo luces", c, CICLO_AMARILLO, CICLO_ROJO);

    avanzar(&c, CICLO_AMARILLO_MS, false, false);
    expect_fase("tras A amarillo B verde", c, CICLO_B_VERDE);
    expect_luces("B verde luces", c, CICLO_ROJO, CICLO_VERDE);

    avanzar(&c, CICLO_VERDE_MS, false, false);
    expect_fase("tras B verde B amarillo", c, CICLO_B_AMARILLO);
    expect_luces("B amarillo luces", c, CICLO_ROJO, CICLO_AMARILLO);

    avanzar(&c, CICLO_AMARILLO_MS, false, false);
    expect_fase("ciclo vuelve a A verde", c, CICLO_A_VERDE);
    expect_eq_u32("nuevo verde 5s", c.restante_ms, CICLO_VERDE_MS);
  }

  // --- A verde: conserva resto ---
  {
    Ciclo c;
    ciclo_init(&c);
    avanzar(&c, 2000, false, false);
    expect_eq_u32("A verde resto 3s", c.restante_ms, 3000);
    avanzar(&c, 0, true, true);
    expect_fase("A verde -> ambulancia", c, CICLO_AMBULANCIA);
    expect_luces("ambulancia luces", c, CICLO_VERDE, CICLO_ROJO);
    expect_true("LCD ambulancia en prioridad", ciclo_muestra_ambulancia(&c));

    avanzar(&c, 8000, false, true);
    expect_fase("sigue ambulancia con sirena", c, CICLO_AMBULANCIA);
    expect_eq_u32("resto A no consume ambulancia", c.restante_guardado_ms, 3000);

    avanzar(&c, 10, false, false);
    expect_fase("fin -> retoma A verde", c, CICLO_A_VERDE);
    expect_eq_u32("retoma con 3s", c.restante_ms, 3000);
    expect_true("LCD normal al retomar", !ciclo_muestra_ambulancia(&c));
  }

  // --- A amarillo: despeje A completo y luego B verde ---
  {
    Ciclo c;
    ciclo_init(&c);
    avanzar(&c, CICLO_VERDE_MS, false, false);
    avanzar(&c, 500, false, false);
    expect_fase("en A amarillo", c, CICLO_A_AMARILLO);
    avanzar(&c, 0, true, true);
    expect_fase("A amarillo -> ambulancia", c, CICLO_AMBULANCIA);
    expect_luces("abre A verde", c, CICLO_VERDE, CICLO_ROJO);

    avanzar(&c, 100, false, false);
    expect_fase("fin A amarillo -> despeje A", c, CICLO_DESPEJE_SALIDA);
    expect_luces("despeje A luces", c, CICLO_AMARILLO, CICLO_ROJO);
    expect_true("LCD normal en despeje salida", !ciclo_muestra_ambulancia(&c));
    expect_eq_u32("despeje A 2s", c.restante_ms, CICLO_AMARILLO_MS);

    avanzar(&c, CICLO_AMARILLO_MS, false, false);
    expect_fase("despues despeje B verde", c, CICLO_B_VERDE);
    expect_eq_u32("B verde completo", c.restante_ms, CICLO_VERDE_MS);
  }

  // --- B verde: despeje entrada, ambulancia, despeje salida, retoma resto ---
  {
    Ciclo c;
    ciclo_init(&c);
    avanzar(&c, CICLO_VERDE_MS, false, false);
    avanzar(&c, CICLO_AMARILLO_MS, false, false);
    avanzar(&c, 1500, false, false);
    expect_fase("en B verde", c, CICLO_B_VERDE);
    expect_eq_u32("B verde resto 3.5s", c.restante_ms, 3500);

    avanzar(&c, 0, true, true);
    expect_fase("B verde -> despeje B", c, CICLO_DESPEJE_ENTRADA);
    expect_luces("despeje B luces", c, CICLO_ROJO, CICLO_AMARILLO);
    expect_true("LCD ambulancia en despeje entrada", ciclo_muestra_ambulancia(&c));
    expect_eq_u32("despeje B 2s", c.restante_ms, CICLO_AMARILLO_MS);
    expect_eq_u32("congela resto B", c.restante_guardado_ms, 3500);

    avanzar(&c, CICLO_AMARILLO_MS, false, true);
    expect_fase("despues despeje B -> ambulancia", c, CICLO_AMBULANCIA);
    expect_luces("ambulancia tras despeje", c, CICLO_VERDE, CICLO_ROJO);

    avanzar(&c, 50, false, false);
    expect_fase("fin B verde -> despeje A", c, CICLO_DESPEJE_SALIDA);
    expect_luces("despeje salida A", c, CICLO_AMARILLO, CICLO_ROJO);

    avanzar(&c, CICLO_AMARILLO_MS, false, false);
    expect_fase("retoma B verde", c, CICLO_B_VERDE);
    expect_eq_u32("retoma resto 3.5s", c.restante_ms, 3500);
    expect_luces("B verde luces retoma", c, CICLO_ROJO, CICLO_VERDE);
  }

  // --- Sirena corta durante despeje B ---
  {
    Ciclo c;
    ciclo_init(&c);
    avanzar(&c, CICLO_VERDE_MS, false, false);
    avanzar(&c, CICLO_AMARILLO_MS, false, false);
    avanzar(&c, 1000, false, false);
    avanzar(&c, 0, true, true);
    expect_fase("despeje B activo", c, CICLO_DESPEJE_ENTRADA);
    avanzar(&c, 500, false, false);
    expect_fase("sirena corta -> B verde", c, CICLO_B_VERDE);
    expect_eq_u32("restaura resto congelado", c.restante_ms, 4000);
    expect_luces("B verde otra vez", c, CICLO_ROJO, CICLO_VERDE);
    expect_true("LCD normal al cancelar", !ciclo_muestra_ambulancia(&c));
  }

  // --- B amarillo: termina amarillo, ambulancia, luego A verde 5s ---
  {
    Ciclo c;
    ciclo_init(&c);
    avanzar(&c, CICLO_VERDE_MS, false, false);
    avanzar(&c, CICLO_AMARILLO_MS, false, false);
    avanzar(&c, CICLO_VERDE_MS, false, false);
    avanzar(&c, 800, false, false);
    expect_fase("en B amarillo", c, CICLO_B_AMARILLO);
    expect_eq_u32("B amarillo resto 1.2s", c.restante_ms, 1200);

    avanzar(&c, 0, true, true);
    expect_fase("sigue B amarillo pendiente", c, CICLO_B_AMARILLO);
    expect_true("LCD ambulancia pendiente", ciclo_muestra_ambulancia(&c));
    expect_luces("sigue B amarillo luces", c, CICLO_ROJO, CICLO_AMARILLO);

    avanzar(&c, 1200, false, true);
    expect_fase("amarillo listo -> ambulancia", c, CICLO_AMBULANCIA);
    expect_luces("ambulancia desde B amarillo", c, CICLO_VERDE, CICLO_ROJO);

    avanzar(&c, 10, false, false);
    expect_fase("fin -> A verde completo", c, CICLO_A_VERDE);
    expect_eq_u32("A verde 5s", c.restante_ms, CICLO_VERDE_MS);
  }

  // --- Reentrada durante despeje A (venia de B verde) ---
  {
    Ciclo c;
    ciclo_init(&c);
    avanzar(&c, CICLO_VERDE_MS, false, false);
    avanzar(&c, CICLO_AMARILLO_MS, false, false);
    avanzar(&c, 2000, false, false);
    avanzar(&c, 0, true, true);
    avanzar(&c, CICLO_AMARILLO_MS, false, true);
    expect_fase("en ambulancia", c, CICLO_AMBULANCIA);
    avanzar(&c, 10, false, false);
    expect_fase("en despeje A", c, CICLO_DESPEJE_SALIDA);
    expect_eq_u32("B pendiente 3s", c.restante_guardado_ms, 3000);

    avanzar(&c, 400, true, true);
    expect_fase("sirena otra vez -> ambulancia", c, CICLO_AMBULANCIA);
    expect_eq_u32("B sigue pendiente 3s", c.restante_guardado_ms, 3000);

    avanzar(&c, 10, false, false);
    expect_fase("otra vez despeje A", c, CICLO_DESPEJE_SALIDA);
    avanzar(&c, CICLO_AMARILLO_MS, false, false);
    expect_fase("retoma B con mismo resto", c, CICLO_B_VERDE);
    expect_eq_u32("resto B intacto", c.restante_ms, 3000);
  }

  // =====================================================================
  // NUEVO: ambulancia por el carril B (espejo de los casos anteriores)
  // =====================================================================

  // --- B verde: entra directo y conserva el resto ---
  {
    Ciclo c;
    ciclo_init(&c);
    avanzar(&c, CICLO_VERDE_MS, false, false);
    avanzar(&c, CICLO_AMARILLO_MS, false, false);
    avanzar(&c, 2000, false, false);
    expect_fase("[B] en B verde", c, CICLO_B_VERDE);
    expect_eq_u32("[B] B verde resto 3s", c.restante_ms, 3000);

    avanzar_b(&c, 0, true, true);
    expect_fase("[B] B verde -> ambulancia", c, CICLO_AMBULANCIA);
    expect_carril("[B] carril de la ambulancia es B", c, CARRIL_B);
    expect_luces("[B] ambulancia luces (A rojo, B verde)", c, CICLO_ROJO, CICLO_VERDE);
    expect_true("[B] LCD ambulancia", ciclo_muestra_ambulancia(&c));

    avanzar(&c, 8000, false, true);
    expect_eq_u32("[B] resto B no se consume", c.restante_guardado_ms, 3000);

    avanzar(&c, 10, false, false);
    expect_fase("[B] fin -> retoma B verde", c, CICLO_B_VERDE);
    expect_eq_u32("[B] retoma con 3s", c.restante_ms, 3000);
    expect_true("[B] LCD normal al retomar", !ciclo_muestra_ambulancia(&c));
  }

  // --- B amarillo: entra directo; al salir, despeje de B y luego A verde ---
  {
    Ciclo c;
    ciclo_init(&c);
    avanzar(&c, CICLO_VERDE_MS, false, false);
    avanzar(&c, CICLO_AMARILLO_MS, false, false);
    avanzar(&c, CICLO_VERDE_MS, false, false);
    avanzar(&c, 500, false, false);
    expect_fase("[B] en B amarillo", c, CICLO_B_AMARILLO);

    avanzar_b(&c, 0, true, true);
    expect_fase("[B] B amarillo -> ambulancia", c, CICLO_AMBULANCIA);
    expect_luces("[B] abre B verde", c, CICLO_ROJO, CICLO_VERDE);

    avanzar(&c, 100, false, false);
    expect_fase("[B] fin -> despeje de salida", c, CICLO_DESPEJE_SALIDA);
    expect_luces("[B] despeje salida luces (A rojo, B amarillo)", c, CICLO_ROJO, CICLO_AMARILLO);
    expect_true("[B] LCD normal en despeje salida", !ciclo_muestra_ambulancia(&c));

    avanzar(&c, CICLO_AMARILLO_MS, false, false);
    expect_fase("[B] despues A verde", c, CICLO_A_VERDE);
    expect_eq_u32("[B] A verde completo", c.restante_ms, CICLO_VERDE_MS);
  }

  // --- A verde: despeje de entrada (A amarillo), ambulancia B, salida, retoma ---
  {
    Ciclo c;
    ciclo_init(&c);
    avanzar(&c, 1500, false, false);
    expect_fase("[B] en A verde", c, CICLO_A_VERDE);
    expect_eq_u32("[B] A verde resto 3.5s", c.restante_ms, 3500);

    avanzar_b(&c, 0, true, true);
    expect_fase("[B] A verde -> despeje entrada", c, CICLO_DESPEJE_ENTRADA);
    expect_luces("[B] despeje entrada luces (A amarillo, B rojo)", c, CICLO_AMARILLO, CICLO_ROJO);
    expect_true("[B] LCD ambulancia en despeje entrada", ciclo_muestra_ambulancia(&c));
    expect_eq_u32("[B] despeje entrada 2s", c.restante_ms, CICLO_AMARILLO_MS);
    expect_eq_u32("[B] congela resto A", c.restante_guardado_ms, 3500);

    avanzar(&c, CICLO_AMARILLO_MS, false, true);
    expect_fase("[B] despues despeje -> ambulancia", c, CICLO_AMBULANCIA);
    expect_luces("[B] ambulancia luces (A rojo, B verde)", c, CICLO_ROJO, CICLO_VERDE);

    avanzar(&c, 50, false, false);
    expect_fase("[B] fin -> despeje salida", c, CICLO_DESPEJE_SALIDA);
    expect_luces("[B] despeje salida luces (A rojo, B amarillo)", c, CICLO_ROJO, CICLO_AMARILLO);

    avanzar(&c, CICLO_AMARILLO_MS, false, false);
    expect_fase("[B] retoma A verde", c, CICLO_A_VERDE);
    expect_eq_u32("[B] retoma resto 3.5s", c.restante_ms, 3500);
    expect_luces("[B] A verde luces retoma", c, CICLO_VERDE, CICLO_ROJO);
  }

  // --- Sirena corta durante el despeje de entrada (ambulancia B) ---
  {
    Ciclo c;
    ciclo_init(&c);
    avanzar(&c, 1000, false, false);
    avanzar_b(&c, 0, true, true);
    expect_fase("[B] despeje entrada activo", c, CICLO_DESPEJE_ENTRADA);
    avanzar(&c, 500, false, false);
    expect_fase("[B] sirena corta -> A verde", c, CICLO_A_VERDE);
    expect_eq_u32("[B] restaura resto congelado", c.restante_ms, 4000);
    expect_luces("[B] A verde otra vez", c, CICLO_VERDE, CICLO_ROJO);
    expect_true("[B] LCD normal al cancelar", !ciclo_muestra_ambulancia(&c));
  }

  // --- A amarillo: termina el amarillo, ambulancia B, luego B verde 5s ---
  {
    Ciclo c;
    ciclo_init(&c);
    avanzar(&c, CICLO_VERDE_MS, false, false);
    avanzar(&c, 800, false, false);
    expect_fase("[B] en A amarillo", c, CICLO_A_AMARILLO);
    expect_eq_u32("[B] A amarillo resto 1.2s", c.restante_ms, 1200);

    avanzar_b(&c, 0, true, true);
    expect_fase("[B] sigue A amarillo pendiente", c, CICLO_A_AMARILLO);
    expect_true("[B] LCD ambulancia pendiente", ciclo_muestra_ambulancia(&c));
    expect_luces("[B] sigue A amarillo luces", c, CICLO_AMARILLO, CICLO_ROJO);

    avanzar(&c, 1200, false, true);
    expect_fase("[B] amarillo listo -> ambulancia", c, CICLO_AMBULANCIA);
    expect_luces("[B] ambulancia desde A amarillo", c, CICLO_ROJO, CICLO_VERDE);

    avanzar(&c, 10, false, false);
    expect_fase("[B] fin -> B verde completo", c, CICLO_B_VERDE);
    expect_eq_u32("[B] B verde 5s", c.restante_ms, CICLO_VERDE_MS);
  }

  // --- Reentrada durante despeje de salida (ambulancia B, venia de A verde) ---
  {
    Ciclo c;
    ciclo_init(&c);
    avanzar(&c, 2000, false, false);
    avanzar_b(&c, 0, true, true);
    avanzar(&c, CICLO_AMARILLO_MS, false, true);
    expect_fase("[B] en ambulancia", c, CICLO_AMBULANCIA);
    avanzar(&c, 10, false, false);
    expect_fase("[B] en despeje salida", c, CICLO_DESPEJE_SALIDA);
    expect_eq_u32("[B] A pendiente 3s", c.restante_guardado_ms, 3000);

    avanzar_b(&c, 400, true, true);
    expect_fase("[B] sirena otra vez -> ambulancia", c, CICLO_AMBULANCIA);
    expect_eq_u32("[B] A sigue pendiente 3s", c.restante_guardado_ms, 3000);

    avanzar(&c, 10, false, false);
    avanzar(&c, CICLO_AMARILLO_MS, false, false);
    expect_fase("[B] retoma A con mismo resto", c, CICLO_A_VERDE);
    expect_eq_u32("[B] resto A intacto", c.restante_ms, 3000);
  }

  // =====================================================================
  // NUEVO: decisión entre los dos carriles
  // =====================================================================

  // --- Las dos sirenas a la vez: desempata A ---
  {
    Ciclo c;
    ciclo_init(&c);
    ciclo_avanzar(&c, 0, true, true, true);
    expect_fase("[2] empate -> ambulancia", c, CICLO_AMBULANCIA);
    expect_carril("[2] empate gana A", c, CARRIL_A);
  }

  // --- Con ambulancia en A, la sirena de B se ignora ---
  {
    Ciclo c;
    ciclo_init(&c);
    ciclo_avanzar(&c, 0, true, false, true);
    expect_carril("[2] ambulancia en A", c, CARRIL_A);
    ciclo_avanzar(&c, 100, false, true, true);
    expect_fase("[2] sigue ambulancia", c, CICLO_AMBULANCIA);
    expect_carril("[2] B no le quita el carril a A", c, CARRIL_A);
    expect_luces("[2] A sigue verde", c, CICLO_VERDE, CICLO_ROJO);
  }

  // --- Con ambulancia en B, la sirena de A se ignora (tambien en el despeje) ---
  {
    Ciclo c;
    ciclo_init(&c);
    ciclo_avanzar(&c, 0, false, true, true);       // A verde -> despeje entrada
    ciclo_avanzar(&c, CICLO_AMARILLO_MS, true, false, true);
    expect_fase("[2] ambulancia en B", c, CICLO_AMBULANCIA);
    expect_carril("[2] A no le quita el carril a B", c, CARRIL_B);
    ciclo_avanzar(&c, 10, false, false, false);
    expect_fase("[2] despeje salida de B", c, CICLO_DESPEJE_SALIDA);
    ciclo_avanzar(&c, 100, true, false, false);    // suena A, pero la ambulancia era B
    expect_fase("[2] sirena de A no reentra", c, CICLO_DESPEJE_SALIDA);
  }

  // --- Una ambulancia por B y despues otra por A: el carril se actualiza ---
  {
    Ciclo c;
    ciclo_init(&c);
    avanzar(&c, CICLO_VERDE_MS, false, false);
    avanzar(&c, CICLO_AMARILLO_MS, false, false);
    avanzar(&c, 2000, false, false);
    avanzar_b(&c, 0, true, true);
    avanzar(&c, 10, false, false);
    expect_fase("[2] primera ambulancia (B) terminada", c, CICLO_B_VERDE);
    expect_carril("[2] la primera fue por B", c, CARRIL_B);

    avanzar(&c, c.restante_ms, false, false);
    avanzar(&c, CICLO_AMARILLO_MS, false, false);
    expect_fase("[2] ciclo normal vuelve a A verde", c, CICLO_A_VERDE);

    avanzar(&c, 0, true, true);
    expect_fase("[2] segunda ambulancia (A)", c, CICLO_AMBULANCIA);
    expect_carril("[2] la segunda fue por A", c, CARRIL_A);
    expect_luces("[2] luces A verde, B rojo", c, CICLO_VERDE, CICLO_ROJO);
  }

  if (g_failed) {
    std::printf("%d test(s) failed\n", g_failed);
    return 1;
  }
  std::printf("all tests passed\n");
  return 0;
}

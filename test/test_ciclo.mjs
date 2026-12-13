// Host runner mirroring src/ciclo.h when no system g++ is available.
const CICLO_VERDE_MS = 5000;
const CICLO_AMARILLO_MS = 2000;

const CICLO_ROJO = 0, CICLO_AMARILLO = 1, CICLO_VERDE = 2;
const CARRIL_A = 0, CARRIL_B = 1;
const CICLO_A_VERDE = 0, CICLO_A_AMARILLO = 1, CICLO_B_VERDE = 2, CICLO_B_AMARILLO = 3;
const CICLO_AMBULANCIA = 4, CICLO_DESPEJE_ENTRADA = 5, CICLO_DESPEJE_SALIDA = 6;
const CICLO_ORIGEN_NINGUNO = 0, CICLO_ORIGEN_PROPIO_VERDE = 1, CICLO_ORIGEN_PROPIO_AMARILLO = 2;
const CICLO_ORIGEN_OTRO_VERDE = 3, CICLO_ORIGEN_OTRO_AMARILLO = 4;

function ciclo_init() {
  return {
    fase: CICLO_A_VERDE,
    restante_ms: CICLO_VERDE_MS,
    origen: CICLO_ORIGEN_NINGUNO,
    restante_guardado_ms: 0,
    ambulancia_pendiente: false,
    carril: CARRIL_A,
  };
}

function ciclo_otro_carril(k) { return k === CARRIL_A ? CARRIL_B : CARRIL_A; }
function ciclo_fase_verde(k) { return k === CARRIL_A ? CICLO_A_VERDE : CICLO_B_VERDE; }

function ciclo_origen_de(fase, carril) {
  const es_a = carril === CARRIL_A;
  switch (fase) {
    case CICLO_A_VERDE: return es_a ? CICLO_ORIGEN_PROPIO_VERDE : CICLO_ORIGEN_OTRO_VERDE;
    case CICLO_A_AMARILLO: return es_a ? CICLO_ORIGEN_PROPIO_AMARILLO : CICLO_ORIGEN_OTRO_AMARILLO;
    case CICLO_B_VERDE: return es_a ? CICLO_ORIGEN_OTRO_VERDE : CICLO_ORIGEN_PROPIO_VERDE;
    case CICLO_B_AMARILLO: return es_a ? CICLO_ORIGEN_OTRO_AMARILLO : CICLO_ORIGEN_PROPIO_AMARILLO;
    default: return CICLO_ORIGEN_NINGUNO;
  }
}

function ciclo_luz(c, k) {
  const propio = k === c.carril;
  switch (c.fase) {
    case CICLO_A_VERDE: return k === CARRIL_A ? CICLO_VERDE : CICLO_ROJO;
    case CICLO_A_AMARILLO: return k === CARRIL_A ? CICLO_AMARILLO : CICLO_ROJO;
    case CICLO_B_VERDE: return k === CARRIL_B ? CICLO_VERDE : CICLO_ROJO;
    case CICLO_B_AMARILLO: return k === CARRIL_B ? CICLO_AMARILLO : CICLO_ROJO;
    case CICLO_AMBULANCIA: return propio ? CICLO_VERDE : CICLO_ROJO;
    case CICLO_DESPEJE_SALIDA: return propio ? CICLO_AMARILLO : CICLO_ROJO;
    case CICLO_DESPEJE_ENTRADA: return propio ? CICLO_ROJO : CICLO_AMARILLO;
  }
  return CICLO_ROJO;
}
const ciclo_luz_a = (c) => ciclo_luz(c, CARRIL_A);
const ciclo_luz_b = (c) => ciclo_luz(c, CARRIL_B);

function ciclo_muestra_ambulancia(c) {
  return c.fase === CICLO_AMBULANCIA || c.fase === CICLO_DESPEJE_ENTRADA || c.ambulancia_pendiente;
}

function ciclo_entrar_ambulancia(c) {
  c.fase = CICLO_AMBULANCIA;
  c.restante_ms = 0;
  c.ambulancia_pendiente = false;
}

function ciclo_salir_ambulancia(c) {
  switch (c.origen) {
    case CICLO_ORIGEN_PROPIO_VERDE:
      c.fase = ciclo_fase_verde(c.carril);
      c.restante_ms = c.restante_guardado_ms;
      c.origen = CICLO_ORIGEN_NINGUNO;
      c.restante_guardado_ms = 0;
      break;
    case CICLO_ORIGEN_PROPIO_AMARILLO:
    case CICLO_ORIGEN_OTRO_VERDE:
      c.fase = CICLO_DESPEJE_SALIDA;
      c.restante_ms = CICLO_AMARILLO_MS;
      break;
    case CICLO_ORIGEN_OTRO_AMARILLO:
      c.fase = ciclo_fase_verde(c.carril);
      c.restante_ms = CICLO_VERDE_MS;
      c.origen = CICLO_ORIGEN_NINGUNO;
      c.restante_guardado_ms = 0;
      break;
    default:
      c.fase = ciclo_fase_verde(c.carril);
      c.restante_ms = CICLO_VERDE_MS;
      break;
  }
}

function ciclo_siguiente_normal(c) {
  switch (c.fase) {
    case CICLO_A_VERDE: c.fase = CICLO_A_AMARILLO; c.restante_ms = CICLO_AMARILLO_MS; break;
    case CICLO_A_AMARILLO: c.fase = CICLO_B_VERDE; c.restante_ms = CICLO_VERDE_MS; break;
    case CICLO_B_VERDE: c.fase = CICLO_B_AMARILLO; c.restante_ms = CICLO_AMARILLO_MS; break;
    case CICLO_B_AMARILLO: c.fase = CICLO_A_VERDE; c.restante_ms = CICLO_VERDE_MS; break;
  }
}

function ciclo_avanzar(c, dt_ms, patron_a, patron_b, sirena_activa) {
  if (c.fase === CICLO_AMBULANCIA) {
    if (!sirena_activa) ciclo_salir_ambulancia(c);
    return;
  }
  if (c.fase === CICLO_DESPEJE_ENTRADA) {
    if (!sirena_activa) {
      c.fase = ciclo_fase_verde(ciclo_otro_carril(c.carril));
      c.restante_ms = c.restante_guardado_ms;
      c.origen = CICLO_ORIGEN_NINGUNO;
      c.restante_guardado_ms = 0;
      c.ambulancia_pendiente = false;
      return;
    }
    if (dt_ms >= c.restante_ms) ciclo_entrar_ambulancia(c);
    else c.restante_ms -= dt_ms;
    return;
  }
  if (c.fase === CICLO_DESPEJE_SALIDA) {
    const patron_propio = c.carril === CARRIL_A ? patron_a : patron_b;
    if (patron_propio) {
      ciclo_entrar_ambulancia(c);
      return;
    }
    if (dt_ms >= c.restante_ms) {
      c.fase = ciclo_fase_verde(ciclo_otro_carril(c.carril));
      if (c.origen === CICLO_ORIGEN_OTRO_VERDE) c.restante_ms = c.restante_guardado_ms;
      else c.restante_ms = CICLO_VERDE_MS;
      c.origen = CICLO_ORIGEN_NINGUNO;
      c.restante_guardado_ms = 0;
    } else c.restante_ms -= dt_ms;
    return;
  }
  if (c.ambulancia_pendiente) {
    if (dt_ms >= c.restante_ms) ciclo_entrar_ambulancia(c);
    else c.restante_ms -= dt_ms;
    return;
  }
  if (patron_a || patron_b) {
    c.carril = patron_a ? CARRIL_A : CARRIL_B;
    c.origen = ciclo_origen_de(c.fase, c.carril);
    switch (c.origen) {
      case CICLO_ORIGEN_PROPIO_VERDE:
        c.restante_guardado_ms = c.restante_ms;
        ciclo_entrar_ambulancia(c);
        return;
      case CICLO_ORIGEN_PROPIO_AMARILLO:
        c.restante_guardado_ms = 0;
        ciclo_entrar_ambulancia(c);
        return;
      case CICLO_ORIGEN_OTRO_VERDE:
        c.restante_guardado_ms = c.restante_ms;
        c.fase = CICLO_DESPEJE_ENTRADA;
        c.restante_ms = CICLO_AMARILLO_MS;
        return;
      case CICLO_ORIGEN_OTRO_AMARILLO:
        c.restante_guardado_ms = 0;
        c.ambulancia_pendiente = true;
        return;
    }
  }
  if (dt_ms >= c.restante_ms) ciclo_siguiente_normal(c);
  else c.restante_ms -= dt_ms;
}

// Sirena detectada en el carril A / en el carril B.
const avanzar = (c, dt, patron, sirena) => ciclo_avanzar(c, dt, patron, false, sirena);
const avanzar_b = (c, dt, patron, sirena) => ciclo_avanzar(c, dt, false, patron, sirena);

let failed = 0;
function expect_true(name, cond) {
  if (!cond) { console.log(`FAIL: ${name}`); failed++; }
  else console.log(`PASS: ${name}`);
}
function expect_eq(name, got, want) {
  if (got !== want) { console.log(`FAIL: ${name} (got ${got} want ${want})`); failed++; }
  else console.log(`PASS: ${name}`);
}
function expect_luces(name, c, a, b) {
  expect_eq(`${name} (A)`, ciclo_luz_a(c), a);
  expect_eq(`${name} (B)`, ciclo_luz_b(c), b);
}

// ---------- Ciclo normal ----------
{
  const c = ciclo_init();
  expect_eq("init A verde", c.fase, CICLO_A_VERDE);
  expect_luces("init luces", c, CICLO_VERDE, CICLO_ROJO);
  expect_eq("init 5s", c.restante_ms, CICLO_VERDE_MS);
  avanzar(c, CICLO_VERDE_MS, false, false);
  expect_eq("tras 5s A amarillo", c.fase, CICLO_A_AMARILLO);
  avanzar(c, CICLO_AMARILLO_MS, false, false);
  expect_eq("tras A amarillo B verde", c.fase, CICLO_B_VERDE);
  avanzar(c, CICLO_VERDE_MS, false, false);
  expect_eq("tras B verde B amarillo", c.fase, CICLO_B_AMARILLO);
  avanzar(c, CICLO_AMARILLO_MS, false, false);
  expect_eq("ciclo vuelve a A verde", c.fase, CICLO_A_VERDE);
}

// ---------- Ambulancia por el carril A (casos originales) ----------
{
  const c = ciclo_init();
  avanzar(c, 2000, false, false);
  expect_eq("A verde resto 3s", c.restante_ms, 3000);
  avanzar(c, 0, true, true);
  expect_eq("A verde -> ambulancia", c.fase, CICLO_AMBULANCIA);
  expect_true("LCD ambulancia", ciclo_muestra_ambulancia(c));
  avanzar(c, 8000, false, true);
  expect_eq("resto A no consume", c.restante_guardado_ms, 3000);
  avanzar(c, 10, false, false);
  expect_eq("fin -> retoma A verde", c.fase, CICLO_A_VERDE);
  expect_eq("retoma con 3s", c.restante_ms, 3000);
}
{
  const c = ciclo_init();
  avanzar(c, CICLO_VERDE_MS, false, false);
  avanzar(c, 500, false, false);
  avanzar(c, 0, true, true);
  expect_eq("A amarillo -> ambulancia", c.fase, CICLO_AMBULANCIA);
  avanzar(c, 100, false, false);
  expect_eq("fin A amarillo -> despeje salida", c.fase, CICLO_DESPEJE_SALIDA);
  expect_true("LCD normal despeje", !ciclo_muestra_ambulancia(c));
  avanzar(c, CICLO_AMARILLO_MS, false, false);
  expect_eq("despues despeje B verde", c.fase, CICLO_B_VERDE);
  expect_eq("B verde completo", c.restante_ms, CICLO_VERDE_MS);
}
{
  const c = ciclo_init();
  avanzar(c, CICLO_VERDE_MS, false, false);
  avanzar(c, CICLO_AMARILLO_MS, false, false);
  avanzar(c, 1500, false, false);
  avanzar(c, 0, true, true);
  expect_eq("B verde -> despeje entrada", c.fase, CICLO_DESPEJE_ENTRADA);
  expect_eq("congela resto B", c.restante_guardado_ms, 3500);
  avanzar(c, CICLO_AMARILLO_MS, false, true);
  expect_eq("despues despeje -> ambulancia", c.fase, CICLO_AMBULANCIA);
  avanzar(c, 50, false, false);
  expect_eq("fin B verde -> despeje salida", c.fase, CICLO_DESPEJE_SALIDA);
  avanzar(c, CICLO_AMARILLO_MS, false, false);
  expect_eq("retoma B verde", c.fase, CICLO_B_VERDE);
  expect_eq("retoma resto 3.5s", c.restante_ms, 3500);
}
{
  const c = ciclo_init();
  avanzar(c, CICLO_VERDE_MS, false, false);
  avanzar(c, CICLO_AMARILLO_MS, false, false);
  avanzar(c, 1000, false, false);
  avanzar(c, 0, true, true);
  avanzar(c, 500, false, false);
  expect_eq("sirena corta -> B verde", c.fase, CICLO_B_VERDE);
  expect_eq("restaura resto congelado", c.restante_ms, 4000);
}
{
  const c = ciclo_init();
  avanzar(c, CICLO_VERDE_MS, false, false);
  avanzar(c, CICLO_AMARILLO_MS, false, false);
  avanzar(c, CICLO_VERDE_MS, false, false);
  avanzar(c, 800, false, false);
  avanzar(c, 0, true, true);
  expect_eq("sigue B amarillo pendiente", c.fase, CICLO_B_AMARILLO);
  expect_true("LCD ambulancia pendiente", ciclo_muestra_ambulancia(c));
  avanzar(c, 1200, false, true);
  expect_eq("amarillo listo -> ambulancia", c.fase, CICLO_AMBULANCIA);
  avanzar(c, 10, false, false);
  expect_eq("fin -> A verde completo", c.fase, CICLO_A_VERDE);
  expect_eq("A verde 5s", c.restante_ms, CICLO_VERDE_MS);
}
{
  const c = ciclo_init();
  avanzar(c, CICLO_VERDE_MS, false, false);
  avanzar(c, CICLO_AMARILLO_MS, false, false);
  avanzar(c, 2000, false, false);
  avanzar(c, 0, true, true);
  avanzar(c, CICLO_AMARILLO_MS, false, true);
  avanzar(c, 10, false, false);
  expect_eq("en despeje salida", c.fase, CICLO_DESPEJE_SALIDA);
  expect_eq("B pendiente 3s", c.restante_guardado_ms, 3000);
  avanzar(c, 400, true, true);
  expect_eq("sirena otra vez -> ambulancia", c.fase, CICLO_AMBULANCIA);
  expect_eq("B sigue pendiente 3s", c.restante_guardado_ms, 3000);
  avanzar(c, 10, false, false);
  avanzar(c, CICLO_AMARILLO_MS, false, false);
  expect_eq("retoma B con mismo resto", c.fase, CICLO_B_VERDE);
  expect_eq("resto B intacto", c.restante_ms, 3000);
}

// ---------- NUEVO: ambulancia por el carril B (espejo) ----------
{
  const c = ciclo_init();
  avanzar(c, CICLO_VERDE_MS, false, false);
  avanzar(c, CICLO_AMARILLO_MS, false, false);
  avanzar(c, 2000, false, false);
  expect_eq("[B] B verde resto 3s", c.restante_ms, 3000);
  avanzar_b(c, 0, true, true);
  expect_eq("[B] B verde -> ambulancia", c.fase, CICLO_AMBULANCIA);
  expect_eq("[B] carril B", c.carril, CARRIL_B);
  expect_luces("[B] ambulancia luces (A rojo, B verde)", c, CICLO_ROJO, CICLO_VERDE);
  expect_true("[B] LCD ambulancia", ciclo_muestra_ambulancia(c));
  avanzar(c, 8000, false, true);
  expect_eq("[B] resto B no se consume", c.restante_guardado_ms, 3000);
  avanzar(c, 10, false, false);
  expect_eq("[B] fin -> retoma B verde", c.fase, CICLO_B_VERDE);
  expect_eq("[B] retoma con 3s", c.restante_ms, 3000);
}
{
  const c = ciclo_init();
  avanzar(c, CICLO_VERDE_MS, false, false);
  avanzar(c, CICLO_AMARILLO_MS, false, false);
  avanzar(c, CICLO_VERDE_MS, false, false);
  avanzar(c, 500, false, false);
  expect_eq("[B] en B amarillo", c.fase, CICLO_B_AMARILLO);
  avanzar_b(c, 0, true, true);
  expect_eq("[B] B amarillo -> ambulancia", c.fase, CICLO_AMBULANCIA);
  expect_luces("[B] abre B verde", c, CICLO_ROJO, CICLO_VERDE);
  avanzar(c, 100, false, false);
  expect_eq("[B] fin -> despeje salida", c.fase, CICLO_DESPEJE_SALIDA);
  expect_luces("[B] despeje salida (A rojo, B amarillo)", c, CICLO_ROJO, CICLO_AMARILLO);
  expect_true("[B] LCD normal en despeje salida", !ciclo_muestra_ambulancia(c));
  avanzar(c, CICLO_AMARILLO_MS, false, false);
  expect_eq("[B] despues A verde", c.fase, CICLO_A_VERDE);
  expect_eq("[B] A verde completo", c.restante_ms, CICLO_VERDE_MS);
}
{
  const c = ciclo_init();
  avanzar(c, 1500, false, false);
  expect_eq("[B] A verde resto 3.5s", c.restante_ms, 3500);
  avanzar_b(c, 0, true, true);
  expect_eq("[B] A verde -> despeje entrada", c.fase, CICLO_DESPEJE_ENTRADA);
  expect_luces("[B] despeje entrada (A amarillo, B rojo)", c, CICLO_AMARILLO, CICLO_ROJO);
  expect_true("[B] LCD ambulancia en despeje entrada", ciclo_muestra_ambulancia(c));
  expect_eq("[B] congela resto A", c.restante_guardado_ms, 3500);
  avanzar(c, CICLO_AMARILLO_MS, false, true);
  expect_eq("[B] despues despeje -> ambulancia", c.fase, CICLO_AMBULANCIA);
  expect_luces("[B] ambulancia (A rojo, B verde)", c, CICLO_ROJO, CICLO_VERDE);
  avanzar(c, 50, false, false);
  expect_eq("[B] fin -> despeje salida", c.fase, CICLO_DESPEJE_SALIDA);
  avanzar(c, CICLO_AMARILLO_MS, false, false);
  expect_eq("[B] retoma A verde", c.fase, CICLO_A_VERDE);
  expect_eq("[B] retoma resto 3.5s", c.restante_ms, 3500);
}
{
  const c = ciclo_init();
  avanzar(c, 1000, false, false);
  avanzar_b(c, 0, true, true);
  expect_eq("[B] despeje entrada activo", c.fase, CICLO_DESPEJE_ENTRADA);
  avanzar(c, 500, false, false);
  expect_eq("[B] sirena corta -> A verde", c.fase, CICLO_A_VERDE);
  expect_eq("[B] restaura resto congelado", c.restante_ms, 4000);
}
{
  const c = ciclo_init();
  avanzar(c, CICLO_VERDE_MS, false, false);
  avanzar(c, 800, false, false);
  expect_eq("[B] A amarillo resto 1.2s", c.restante_ms, 1200);
  avanzar_b(c, 0, true, true);
  expect_eq("[B] sigue A amarillo pendiente", c.fase, CICLO_A_AMARILLO);
  expect_true("[B] LCD ambulancia pendiente", ciclo_muestra_ambulancia(c));
  avanzar(c, 1200, false, true);
  expect_eq("[B] amarillo listo -> ambulancia", c.fase, CICLO_AMBULANCIA);
  expect_luces("[B] ambulancia desde A amarillo", c, CICLO_ROJO, CICLO_VERDE);
  avanzar(c, 10, false, false);
  expect_eq("[B] fin -> B verde completo", c.fase, CICLO_B_VERDE);
  expect_eq("[B] B verde 5s", c.restante_ms, CICLO_VERDE_MS);
}
{
  const c = ciclo_init();
  avanzar(c, 2000, false, false);
  avanzar_b(c, 0, true, true);
  avanzar(c, CICLO_AMARILLO_MS, false, true);
  avanzar(c, 10, false, false);
  expect_eq("[B] en despeje salida", c.fase, CICLO_DESPEJE_SALIDA);
  expect_eq("[B] A pendiente 3s", c.restante_guardado_ms, 3000);
  avanzar_b(c, 400, true, true);
  expect_eq("[B] sirena otra vez -> ambulancia", c.fase, CICLO_AMBULANCIA);
  expect_eq("[B] A sigue pendiente 3s", c.restante_guardado_ms, 3000);
  avanzar(c, 10, false, false);
  avanzar(c, CICLO_AMARILLO_MS, false, false);
  expect_eq("[B] retoma A con mismo resto", c.fase, CICLO_A_VERDE);
  expect_eq("[B] resto A intacto", c.restante_ms, 3000);
}

// ---------- NUEVO: decisión entre los dos carriles ----------
{
  const c = ciclo_init();
  ciclo_avanzar(c, 0, true, true, true);
  expect_eq("[2] empate -> ambulancia", c.fase, CICLO_AMBULANCIA);
  expect_eq("[2] empate gana A", c.carril, CARRIL_A);
}
{
  const c = ciclo_init();
  ciclo_avanzar(c, 0, true, false, true);
  ciclo_avanzar(c, 100, false, true, true);
  expect_eq("[2] sigue ambulancia", c.fase, CICLO_AMBULANCIA);
  expect_eq("[2] B no le quita el carril a A", c.carril, CARRIL_A);
  expect_luces("[2] A sigue verde", c, CICLO_VERDE, CICLO_ROJO);
}
{
  const c = ciclo_init();
  ciclo_avanzar(c, 0, false, true, true);
  ciclo_avanzar(c, CICLO_AMARILLO_MS, true, false, true);
  expect_eq("[2] ambulancia en B", c.fase, CICLO_AMBULANCIA);
  expect_eq("[2] A no le quita el carril a B", c.carril, CARRIL_B);
  ciclo_avanzar(c, 10, false, false, false);
  expect_eq("[2] despeje salida de B", c.fase, CICLO_DESPEJE_SALIDA);
  ciclo_avanzar(c, 100, true, false, false);
  expect_eq("[2] sirena de A no reentra", c.fase, CICLO_DESPEJE_SALIDA);
}
{
  const c = ciclo_init();
  avanzar(c, CICLO_VERDE_MS, false, false);
  avanzar(c, CICLO_AMARILLO_MS, false, false);
  avanzar(c, 2000, false, false);
  avanzar_b(c, 0, true, true);
  avanzar(c, 10, false, false);
  expect_eq("[2] primera ambulancia (B) terminada", c.fase, CICLO_B_VERDE);
  expect_eq("[2] la primera fue por B", c.carril, CARRIL_B);
  avanzar(c, c.restante_ms, false, false);
  avanzar(c, CICLO_AMARILLO_MS, false, false);
  expect_eq("[2] ciclo normal vuelve a A verde", c.fase, CICLO_A_VERDE);
  avanzar(c, 0, true, true);
  expect_eq("[2] segunda ambulancia (A)", c.fase, CICLO_AMBULANCIA);
  expect_eq("[2] la segunda fue por A", c.carril, CARRIL_A);
  expect_luces("[2] luces A verde, B rojo", c, CICLO_VERDE, CICLO_ROJO);
}

if (failed) {
  console.log(`${failed} test(s) failed`);
  process.exit(1);
}
console.log("all tests passed");

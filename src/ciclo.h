#ifndef CICLO_H
#define CICLO_H

#include <stdint.h>

static const uint32_t CICLO_VERDE_MS = 5000;
static const uint32_t CICLO_AMARILLO_MS = 2000;

enum CicloLuz {
  CICLO_ROJO = 0,
  CICLO_AMARILLO = 1,
  CICLO_VERDE = 2
};

enum CicloCarril {
  CARRIL_A = 0,
  CARRIL_B = 1
};

enum CicloFase {
  CICLO_A_VERDE = 0,
  CICLO_A_AMARILLO = 1,
  CICLO_B_VERDE = 2,
  CICLO_B_AMARILLO = 3,
  CICLO_AMBULANCIA = 4,
  CICLO_DESPEJE_ENTRADA = 5,
  CICLO_DESPEJE_SALIDA = 6
};

enum CicloOrigen {
  CICLO_ORIGEN_NINGUNO = 0,
  CICLO_ORIGEN_PROPIO_VERDE = 1,
  CICLO_ORIGEN_PROPIO_AMARILLO = 2,
  CICLO_ORIGEN_OTRO_VERDE = 3,
  CICLO_ORIGEN_OTRO_AMARILLO = 4
};

struct Ciclo {
  CicloFase fase;
  uint32_t restante_ms;
  CicloOrigen origen;
  uint32_t restante_guardado_ms;
  bool ambulancia_pendiente;
  CicloCarril carril; 
};

inline void ciclo_init(Ciclo* c) {
  c->fase = CICLO_A_VERDE;
  c->restante_ms = CICLO_VERDE_MS;
  c->origen = CICLO_ORIGEN_NINGUNO;
  c->restante_guardado_ms = 0;
  c->ambulancia_pendiente = false;
  c->carril = CARRIL_A;
}

inline CicloCarril ciclo_otro_carril(CicloCarril k) {
  return k == CARRIL_A ? CARRIL_B : CARRIL_A;
}

inline CicloFase ciclo_fase_verde(CicloCarril k) {
  return k == CARRIL_A ? CICLO_A_VERDE : CICLO_B_VERDE;
}

inline CicloOrigen ciclo_origen_de(CicloFase fase, CicloCarril carril) {
  const bool es_a = (carril == CARRIL_A);
  switch (fase) {
    case CICLO_A_VERDE:
      return es_a ? CICLO_ORIGEN_PROPIO_VERDE : CICLO_ORIGEN_OTRO_VERDE;
    case CICLO_A_AMARILLO:
      return es_a ? CICLO_ORIGEN_PROPIO_AMARILLO : CICLO_ORIGEN_OTRO_AMARILLO;
    case CICLO_B_VERDE:
      return es_a ? CICLO_ORIGEN_OTRO_VERDE : CICLO_ORIGEN_PROPIO_VERDE;
    case CICLO_B_AMARILLO:
      return es_a ? CICLO_ORIGEN_OTRO_AMARILLO : CICLO_ORIGEN_PROPIO_AMARILLO;
    default:
      return CICLO_ORIGEN_NINGUNO;
  }
}

inline CicloLuz ciclo_luz(const Ciclo* c, CicloCarril k) {
  const bool propio = (k == c->carril);  
  switch (c->fase) {
    case CICLO_A_VERDE:
      return k == CARRIL_A ? CICLO_VERDE : CICLO_ROJO;
    case CICLO_A_AMARILLO:
      return k == CARRIL_A ? CICLO_AMARILLO : CICLO_ROJO;
    case CICLO_B_VERDE:
      return k == CARRIL_B ? CICLO_VERDE : CICLO_ROJO;
    case CICLO_B_AMARILLO:
      return k == CARRIL_B ? CICLO_AMARILLO : CICLO_ROJO;
    case CICLO_AMBULANCIA:
      return propio ? CICLO_VERDE : CICLO_ROJO;
    case CICLO_DESPEJE_SALIDA:
      return propio ? CICLO_AMARILLO : CICLO_ROJO;
    case CICLO_DESPEJE_ENTRADA:
      return propio ? CICLO_ROJO : CICLO_AMARILLO;
  }
  return CICLO_ROJO;
}

inline CicloLuz ciclo_luz_a(const Ciclo* c) { return ciclo_luz(c, CARRIL_A); }
inline CicloLuz ciclo_luz_b(const Ciclo* c) { return ciclo_luz(c, CARRIL_B); }

inline bool ciclo_muestra_ambulancia(const Ciclo* c) {
  return c->fase == CICLO_AMBULANCIA
      || c->fase == CICLO_DESPEJE_ENTRADA
      || c->ambulancia_pendiente;
}

inline void ciclo_entrar_ambulancia(Ciclo* c) {
  c->fase = CICLO_AMBULANCIA;
  c->restante_ms = 0;
  c->ambulancia_pendiente = false;
}

inline void ciclo_salir_ambulancia(Ciclo* c) {
  switch (c->origen) {
    case CICLO_ORIGEN_PROPIO_VERDE:
      c->fase = ciclo_fase_verde(c->carril);
      c->restante_ms = c->restante_guardado_ms;
      c->origen = CICLO_ORIGEN_NINGUNO;
      c->restante_guardado_ms = 0;
      break;
    case CICLO_ORIGEN_PROPIO_AMARILLO:
    case CICLO_ORIGEN_OTRO_VERDE:
      c->fase = CICLO_DESPEJE_SALIDA;
      c->restante_ms = CICLO_AMARILLO_MS;
      break;
    case CICLO_ORIGEN_OTRO_AMARILLO:
      c->fase = ciclo_fase_verde(c->carril);
      c->restante_ms = CICLO_VERDE_MS;
      c->origen = CICLO_ORIGEN_NINGUNO;
      c->restante_guardado_ms = 0;
      break;
    case CICLO_ORIGEN_NINGUNO:
      c->fase = ciclo_fase_verde(c->carril);
      c->restante_ms = CICLO_VERDE_MS;
      break;
  }
}

inline void ciclo_siguiente_normal(Ciclo* c) {
  switch (c->fase) {
    case CICLO_A_VERDE:
      c->fase = CICLO_A_AMARILLO;
      c->restante_ms = CICLO_AMARILLO_MS;
      break;
    case CICLO_A_AMARILLO:
      c->fase = CICLO_B_VERDE;
      c->restante_ms = CICLO_VERDE_MS;
      break;
    case CICLO_B_VERDE:
      c->fase = CICLO_B_AMARILLO;
      c->restante_ms = CICLO_AMARILLO_MS;
      break;
    case CICLO_B_AMARILLO:
      c->fase = CICLO_A_VERDE;
      c->restante_ms = CICLO_VERDE_MS;
      break;
    default:
      break;
  }
}


inline void ciclo_avanzar(Ciclo* c, uint32_t dt_ms,
                          bool patron_a, bool patron_b, bool sirena_activa) {
  if (c->fase == CICLO_AMBULANCIA) {
    if (!sirena_activa) {
      ciclo_salir_ambulancia(c);
    }
    return;
  }

  if (c->fase == CICLO_DESPEJE_ENTRADA) {
    if (!sirena_activa) {
      c->fase = ciclo_fase_verde(ciclo_otro_carril(c->carril));
      c->restante_ms = c->restante_guardado_ms;
      c->origen = CICLO_ORIGEN_NINGUNO;
      c->restante_guardado_ms = 0;
      c->ambulancia_pendiente = false;
      return;
    }
    if (dt_ms >= c->restante_ms) {
      ciclo_entrar_ambulancia(c);
    } else {
      c->restante_ms -= dt_ms;
    }
    return;
  }

  if (c->fase == CICLO_DESPEJE_SALIDA) {

    const bool patron_propio = (c->carril == CARRIL_A) ? patron_a : patron_b;
    if (patron_propio) {
      ciclo_entrar_ambulancia(c);
      return;
    }
    if (dt_ms >= c->restante_ms) {
      c->fase = ciclo_fase_verde(ciclo_otro_carril(c->carril));
      if (c->origen == CICLO_ORIGEN_OTRO_VERDE) {
        c->restante_ms = c->restante_guardado_ms;
      } else {
        c->restante_ms = CICLO_VERDE_MS;
      }
      c->origen = CICLO_ORIGEN_NINGUNO;
      c->restante_guardado_ms = 0;
    } else {
      c->restante_ms -= dt_ms;
    }
    return;
  }

  if (c->ambulancia_pendiente) {
    if (dt_ms >= c->restante_ms) {
      ciclo_entrar_ambulancia(c);
    } else {
      c->restante_ms -= dt_ms;
    }
    return;
  }

  if (patron_a || patron_b) {
    c->carril = patron_a ? CARRIL_A : CARRIL_B;
    c->origen = ciclo_origen_de(c->fase, c->carril);

    switch (c->origen) {
      case CICLO_ORIGEN_PROPIO_VERDE:
        c->restante_guardado_ms = c->restante_ms;
        ciclo_entrar_ambulancia(c);
        return;
      case CICLO_ORIGEN_PROPIO_AMARILLO:
        c->restante_guardado_ms = 0;
        ciclo_entrar_ambulancia(c);
        return;
      case CICLO_ORIGEN_OTRO_VERDE:
        c->restante_guardado_ms = c->restante_ms;
        c->fase = CICLO_DESPEJE_ENTRADA;
        c->restante_ms = CICLO_AMARILLO_MS;
        return;
      case CICLO_ORIGEN_OTRO_AMARILLO:
        c->restante_guardado_ms = 0;
        c->ambulancia_pendiente = true;
        return;
      case CICLO_ORIGEN_NINGUNO:
        break;
    }
  }

  if (dt_ms >= c->restante_ms) {
    ciclo_siguiente_normal(c);
  } else {
    c->restante_ms -= dt_ms;
  }
}

#endif

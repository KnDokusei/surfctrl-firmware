#include "vigilante.h"

const char* nombreAccion(AccionBle a) {
  switch (a) {
    case AccionBle::CortarSobrantes: return "cortar conexiones sobrantes";
    case AccionBle::DetenerAnuncio:  return "detener anuncio (ya hay PC conectado)";
    case AccionBle::CortarSinCifrar: return "cortar conexion sin emparejar";
    case AccionBle::ReanudarAnuncio: return "reanudar anuncio";
    default:                         return "nada";
  }
}

VigilanteBle::VigilanteBle(uint32_t reanudar, uint32_t sinCifrar) : reanudarMs(reanudar), sinCifrarMs(sinCifrar) {}

// Marca el inicio de una condición sostenida, o la olvida si dejó de cumplirse.
static void seguir(bool cond, bool& activa, uint32_t& desde, uint32_t ahoraMs) {
  if (!cond) activa = false;
  else if (!activa) { activa = true; desde = ahoraMs; }
}

AccionBle VigilanteBle::actualizar(const EstadoBle& e, uint32_t ahoraMs) {
  seguir(e.conexiones == 0 && !e.anunciando, sinAnuncio, tSinAnuncio, ahoraMs);
  seguir(e.conexiones >= 1 && !e.cifrado, sinCifrar, tSinCifrar, ahoraMs);

  if (e.conexiones > 1) return AccionBle::CortarSobrantes;
  if (e.conexiones >= 1 && e.anunciando) return AccionBle::DetenerAnuncio;
  if (sinCifrar && ahoraMs - tSinCifrar >= sinCifrarMs) {
    tSinCifrar = ahoraMs;  // si el corte no surte efecto, se reintenta tras otro plazo completo
    return AccionBle::CortarSinCifrar;
  }
  if (sinAnuncio && ahoraMs - tSinAnuncio >= reanudarMs) {
    tSinAnuncio = ahoraMs;
    return AccionBle::ReanudarAnuncio;
  }
  return AccionBle::Nada;
}

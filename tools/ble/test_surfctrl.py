"""Pruebas de lo que depende del sistema en surfctrl.py (sin Bluetooth).

Correr: tools/ble/.venv/bin/python -m unittest discover -s tools/ble -v
"""
import pathlib
import unittest

import surfctrl

RAIZ = pathlib.Path(__file__).resolve().parents[2]


class SegunSistema(unittest.TestCase):
    def test_busqueda_por_servicio(self):
        # En Windows el HID lo maneja el sistema: se busca por el servicio de mantención.
        self.assertEqual(surfctrl.servicio_busqueda("win32"), surfctrl.NUS)
        self.assertEqual(surfctrl.servicio_busqueda("linux"), surfctrl.HID)

    def test_es_surfctrl(self):
        self.assertTrue(surfctrl.es_surfctrl("SurfCtrl3"))
        self.assertFalse(surfctrl.es_surfctrl(None))
        self.assertFalse(surfctrl.es_surfctrl("Mouse"))

    def test_solucion_gatt(self):
        m = "44:7B:30:85:20:B2"
        linux = surfctrl.solucion_gatt("linux", m)
        self.assertIn(f"bluetoothctl remove {m}", linux)
        windows = surfctrl.solucion_gatt("win32", m)
        self.assertIn("Configuración", windows)
        self.assertNotIn("bluetoothctl", windows)

    def test_ruta_diagnostico(self):
        self.assertEqual(surfctrl.RUTA_DIAGNOSTICO.name, "diagnostico.txt")
        self.assertEqual(surfctrl.RUTA_DIAGNOSTICO.parent, pathlib.Path(surfctrl.__file__).resolve().parent)


class Imagen(unittest.TestCase):
    def test_acepta_el_firmware_publicado(self):
        imagen = surfctrl.leer_imagen(str(RAIZ / "firmware" / "surfctrl-c3_supermini.bin"))
        self.assertGreater(len(imagen), 100_000)

    def test_rechaza_lo_que_no_es_una_app(self):
        with self.assertRaises(surfctrl.Fallo):
            surfctrl.leer_imagen(str(RAIZ / "README.md"))


if __name__ == "__main__":
    unittest.main()

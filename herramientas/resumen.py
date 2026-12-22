"""Resume una prueba de enlace a partir de lo guardado del monitor serie.

Uso: python herramientas/resumen.py prueba.txt
"""
import statistics
import sys


def leer(ruta):
    """Devuelve (entregado, latencia_ms, intentos) de cada evento."""
    filas = []
    with open(ruta, encoding="utf-8", errors="replace") as archivo:
        for linea in archivo:
            inicio = linea.find("RES,evento,")
            campos = linea[inicio:].strip().split(",") if inicio >= 0 else []
            if len(campos) == 7:
                filas.append((campos[3] == "1", int(campos[4]), int(campos[5])))
    return filas


def percentil(valores, p):
    """Percentil por rango más próximo."""
    ordenados = sorted(valores)
    return ordenados[max(0, -(-len(ordenados) * p // 100) - 1)]


def main():
    if len(sys.argv) != 2:
        sys.exit(__doc__)
    filas = leer(sys.argv[1])
    if not filas:
        sys.exit("No hay líneas RES,evento en el archivo")

    entregados = [f for f in filas if f[0]]
    print(f"Enviados:         {len(filas)}")
    print(f"Entregados:       {len(entregados)} ({100 * len(entregados) / len(filas):.1f} %)")
    if entregados:
        latencias = [f[1] for f in entregados]
        a_la_primera = sum(f[2] == 1 for f in entregados)
        print(f"A la primera:     {a_la_primera} ({100 * a_la_primera / len(filas):.1f} %)")
        print(f"Latencia media:   {statistics.mean(latencias):.1f} ms")
        print(f"Latencia mediana: {statistics.median(latencias):.1f} ms")
        print(f"Percentil 95:     {percentil(latencias, 95)} ms")
        print(f"Máxima:           {max(latencias)} ms")


if __name__ == "__main__":
    main()

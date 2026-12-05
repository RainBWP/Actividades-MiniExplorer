/* icono.c - Genera src/lupa.ico: cuadrado recto #ffe100 con una lupa negra de trazo redondeado.
   No es parte de la app. Uso:
     gcc -std=c11 -Wall -Wextra -O2 tools\icono.c -o build\icono.exe -lgdi32
     build\icono.exe src\lupa.ico
   Cada tamaño se dibuja a 4x en negro sobre blanco y se reduce promediando (antialias propio),
   luego se mezcla amarillo -> negro según la cobertura. */
#ifndef UNICODE
#define UNICODE
#endif
#include <windows.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define SUPER 4

static const int k_tam[] = { 16, 24, 32, 48, 64, 256 };
#define NTAM ((int)(sizeof k_tam / sizeof k_tam[0]))

/* Paleta RainBW */
static const BYTE AMA_R = 0xFF, AMA_G = 0xE1, AMA_B = 0x00;

/* Dibuja la lupa en un DIB de 32 bits (de arriba hacia abajo) de lado n. Devuelve los bits (malloc). */
static BYTE *Dibujar(int n, int tamFinal)
{
    BITMAPINFO bi;
    ZeroMemory(&bi, sizeof bi);
    bi.bmiHeader.biSize = sizeof(BITMAPINFOHEADER);
    bi.bmiHeader.biWidth = n;
    bi.bmiHeader.biHeight = -n;
    bi.bmiHeader.biPlanes = 1;
    bi.bmiHeader.biBitCount = 32;
    bi.bmiHeader.biCompression = BI_RGB;
    void *bits = NULL;
    HDC dc = CreateCompatibleDC(NULL);
    HBITMAP bmp = CreateDIBSection(dc, &bi, DIB_RGB_COLORS, &bits, NULL, 0);
    if (!bmp || !bits) { DeleteDC(dc); return NULL; }
    HGDIOBJ vb = SelectObject(dc, bmp);
    RECT r = { 0, 0, n, n };
    FillRect(dc, &r, (HBRUSH)GetStockObject(WHITE_BRUSH));

    /* En tamaños chicos el trazo es proporcionalmente más grueso para que se lea */
    double k = tamFinal <= 16 ? 0.15 : tamFinal <= 32 ? 0.13 : 0.11;
    double cx = 0.42 * n, cy = 0.42 * n, rad = 0.235 * n;
    LOGBRUSH lb = { BS_SOLID, RGB(0, 0, 0), 0 };
    HPEN pen = ExtCreatePen(PS_GEOMETRIC | PS_SOLID | PS_ENDCAP_ROUND | PS_JOIN_ROUND,
                            (DWORD)(k * n + 0.5), &lb, 0, NULL);
    HGDIOBJ vp = SelectObject(dc, pen);
    HGDIOBJ vbr = SelectObject(dc, GetStockObject(NULL_BRUSH));
    Ellipse(dc, (int)(cx - rad), (int)(cy - rad), (int)(cx + rad), (int)(cy + rad));
    /* Mango: un poco más grueso que el anillo */
    HPEN mango = ExtCreatePen(PS_GEOMETRIC | PS_SOLID | PS_ENDCAP_ROUND | PS_JOIN_ROUND,
                              (DWORD)(k * 1.35 * n + 0.5), &lb, 0, NULL);
    SelectObject(dc, mango);
    double d = rad * 0.7071 + k * n * 0.35;
    MoveToEx(dc, (int)(cx + d), (int)(cy + d), NULL);
    LineTo(dc, (int)(0.80 * n), (int)(0.80 * n));
    GdiFlush();

    BYTE *copia = (BYTE *)malloc((size_t)n * n * 4);
    if (copia) memcpy(copia, bits, (size_t)n * n * 4);
    SelectObject(dc, vp);
    SelectObject(dc, vbr);
    SelectObject(dc, vb);
    DeleteObject(pen);
    DeleteObject(mango);
    DeleteObject(bmp);
    DeleteDC(dc);
    return copia;
}

/* Imagen final (BGRA, de abajo hacia arriba como pide el ICO) */
static BYTE *Imagen(int s)
{
    int n = s * SUPER;
    BYTE *g = Dibujar(n, s);
    if (!g) return NULL;
    BYTE *out = (BYTE *)malloc((size_t)s * s * 4);
    if (!out) { free(g); return NULL; }
    for (int y = 0; y < s; y++) {
        for (int x = 0; x < s; x++) {
            int suma = 0;
            for (int j = 0; j < SUPER; j++)
                for (int i = 0; i < SUPER; i++)
                    suma += 255 - g[((size_t)(y * SUPER + j) * n + (x * SUPER + i)) * 4 + 1];
            double cob = suma / (255.0 * SUPER * SUPER);       /* 0 = amarillo, 1 = negro */
            BYTE *p = out + ((size_t)(s - 1 - y) * s + x) * 4;
            p[0] = (BYTE)(AMA_B * (1 - cob) + 0.5);
            p[1] = (BYTE)(AMA_G * (1 - cob) + 0.5);
            p[2] = (BYTE)(AMA_R * (1 - cob) + 0.5);
            p[3] = 255;                                        /* cuadrado opaco y recto */
        }
    }
    free(g);
    return out;
}

static void Escribir16(FILE *f, unsigned v) { fputc(v & 0xFF, f); fputc((v >> 8) & 0xFF, f); }
static void Escribir32(FILE *f, unsigned v) { Escribir16(f, v & 0xFFFF); Escribir16(f, v >> 16); }

int main(int argc, char **argv)
{
    if (argc < 2) { fprintf(stderr, "uso: icono.exe salida.ico\n"); return 1; }
    BYTE *img[NTAM];
    unsigned tamRes[NTAM];
    for (int i = 0; i < NTAM; i++) {
        int s = k_tam[i];
        img[i] = Imagen(s);
        if (!img[i]) { fprintf(stderr, "no pude dibujar %d\n", s); return 1; }
        unsigned mascara = (unsigned)(((s + 31) / 32) * 4 * s);
        tamRes[i] = 40u + (unsigned)(s * s * 4) + mascara;
    }
    FILE *f = fopen(argv[1], "wb");
    if (!f) { fprintf(stderr, "no pude crear %s\n", argv[1]); return 1; }
    Escribir16(f, 0);                      /* ICONDIR */
    Escribir16(f, 1);
    Escribir16(f, NTAM);
    unsigned offset = 6u + 16u * NTAM;
    for (int i = 0; i < NTAM; i++) {       /* ICONDIRENTRY */
        int s = k_tam[i];
        fputc(s >= 256 ? 0 : s, f);
        fputc(s >= 256 ? 0 : s, f);
        fputc(0, f);
        fputc(0, f);
        Escribir16(f, 1);
        Escribir16(f, 32);
        Escribir32(f, tamRes[i]);
        Escribir32(f, offset);
        offset += tamRes[i];
    }
    for (int i = 0; i < NTAM; i++) {
        int s = k_tam[i];
        Escribir32(f, 40);                 /* BITMAPINFOHEADER, alto x2 (XOR + AND) */
        Escribir32(f, (unsigned)s);
        Escribir32(f, (unsigned)(s * 2));
        Escribir16(f, 1);
        Escribir16(f, 32);
        Escribir32(f, 0);
        Escribir32(f, (unsigned)(s * s * 4));
        Escribir32(f, 0);
        Escribir32(f, 0);
        Escribir32(f, 0);
        Escribir32(f, 0);
        fwrite(img[i], 1, (size_t)s * s * 4, f);
        unsigned mascara = (unsigned)(((s + 31) / 32) * 4 * s);
        for (unsigned b = 0; b < mascara; b++) fputc(0, f);
        free(img[i]);
    }
    fclose(f);
    printf("listo: %s\n", argv[1]);
    return 0;
}

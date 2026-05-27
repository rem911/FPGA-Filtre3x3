// =============================================================================
// hello_world.c
// Projet IE.2409 — Filtre 3x3 sur image N&B
// ISEP 2026 — DE1-SoC / NIOS2
// =============================================================================
//
// Ce fichier contient :
//   - My_Function_SW : version C pur (filtre logiciel)
//   - My_Function_HW : version utilisant l'IP Verilog hardware
//   - App_UserLoop   : boucle de mesure de performances
//   - main           : initialisation et lancement
//
// UTILISATION :
//   Ligne 78 — changer entre version SW et HW :
//   #define My_Function  My_Function_SW   <- C pur  (Semaine 1)
//   #define My_Function  My_Function_HW   <- IP HW  (Semaine 3)
// =============================================================================

#include <stdio.h>
#include "altera_avalon_performance_counter.h"
#include "DE10Lcd_LibFonc.h"
#include "Lena_256.h"

void App_UserLoop(void);

// =============================================================================
// Configuration générale
// =============================================================================
#define COLOR_BGR_FOND  0x00FF4F4F   // Couleur de fond LCD (rouge-rose)
#define MAX_LAP         20            // Nombre d'itérations pour la mesure

// =============================================================================
// Interface IP Verilog — Adresse Avalon assignée par Platform Designer
// =============================================================================
#define MYIP_BASE       0x04000000
volatile int* MyIP = (volatile int*) MYIP_BASE;

// Conversion coefficient flottant → Q4.8 signé sur 13 bits
// Formule : coef_fixe = round(coef_flottant × 256)
#define Q48(x)  ((int)((x) * 256.0f) & 0x1FFF)

// =============================================================================
// Coefficients du filtre de netteté (sharpening)
//   | 0  -1   0 |
//   |-1   5  -1 |   Somme = 1 → préserve la luminosité globale
//   | 0  -1   0 |
// =============================================================================
static const float Kf[9] = { 0.0f, -1.0f, 0.0f,
                             -1.0f,  5.0f, -1.0f,
                              0.0f, -1.0f, 0.0f };

// Version entière pour la convolution C pur
static const int K[3][3] = {
    { 0, -1,  0 },
    {-1,  5, -1 },
    { 0, -1,  0 }
};

// Buffers résultats
static unsigned char ImgOut[256 * 256];  // Résultat version SW
static unsigned char ImgHW[256 * 256];  // Résultat version HW

// =============================================================================
// VERSION C PUR — My_Function_SW
// Convolution 3×3 entièrement en logiciel sur NIOS2
// =============================================================================
void My_Function_SW(void)
{
    int x, y, i, j, sum;

    for (y = 1; y < 255; y++) {
        for (x = 1; x < 255; x++) {
            sum = 0;
            for (i = -1; i <= 1; i++)
                for (j = -1; j <= 1; j++)
                    sum += (int)Lena256[(y + i) * 256 + (x + j)] * K[i + 1][j + 1];

            // Saturation [0, 255]
            if (sum < 0)   sum = 0;
            if (sum > 255) sum = 255;
            ImgOut[y * 256 + x] = (unsigned char)sum;
        }
    }

    // Affichage côte à côte sur LCD
    DE10Affi_DrawImgMonoBmp(10,  10, 256, 256, Lena256);   // Original (gauche)
    DE10Affi_DrawImgMonoBmp(280, 10, 256, 256, ImgOut);    // Filtré   (droite)
}

// =============================================================================
// INTERFACE IP HARDWARE
// =============================================================================

/**
 * MyIP_LoadCoefs — Envoie les 9 coefficients à l'IP via Avalon
 * À appeler une seule fois avant de traiter l'image.
 */
void MyIP_LoadCoefs(void)
{
    int i;
    // Adresses 1..9 : coefficients Coef[0]..Coef[8] en Q4.8
    for (i = 0; i < 9; i++)
        MyIP[i + 1] = Q48(Kf[i]);
}

/**
 * MyIP_FilterPixel — Calcule un pixel filtré via l'IP hardware
 * @param p : tableau de 9 pixels (fenêtre 3×3, ordre ligne par ligne)
 * @return  : valeur du pixel filtré [0..255]
 */
unsigned char MyIP_FilterPixel(unsigned char p[9])
{
    int i;
    volatile int dummy;

    // Chargement des 9 pixels dans l'IP (adresse 10)
    // Format : [11:8] = index (0-8), [7:0] = valeur pixel
    for (i = 0; i < 9; i++)
        MyIP[10] = (i << 8) | p[i];

    // Déclenchement du calcul (adresse 11)
    MyIP[11] = 1;

    // Synchronisation : lecture de la VERSION force l'attente
    dummy = MyIP[0];
    (void)dummy;

    // Lecture du résultat (adresse 1)
    return (unsigned char)(MyIP[1] & 0xFF);
}

// =============================================================================
// VERSION HARDWARE — My_Function_HW
// Convolution 3×3 déportée vers l'IP Verilog
// =============================================================================
void My_Function_HW(void)
{
    int x, y;
    unsigned char win[9];

    // Charger les coefficients (une seule fois par appel)
    MyIP_LoadCoefs();

    for (y = 1; y < 255; y++) {
        for (x = 1; x < 255; x++) {
            // Extraire la fenêtre 3×3
            win[0] = Lena256[(y - 1) * 256 + (x - 1)];
            win[1] = Lena256[(y - 1) * 256 +  x     ];
            win[2] = Lena256[(y - 1) * 256 + (x + 1)];
            win[3] = Lena256[ y      * 256 + (x - 1)];
            win[4] = Lena256[ y      * 256 +  x     ];
            win[5] = Lena256[ y      * 256 + (x + 1)];
            win[6] = Lena256[(y + 1) * 256 + (x - 1)];
            win[7] = Lena256[(y + 1) * 256 +  x     ];
            win[8] = Lena256[(y + 1) * 256 + (x + 1)];

            // Calcul via l'IP hardware
            ImgHW[y * 256 + x] = MyIP_FilterPixel(win);
        }
    }

    // Affichage côte à côte sur LCD
    DE10Affi_DrawImgMonoBmp(10,  10, 256, 256, Lena256);   // Original (gauche)
    DE10Affi_DrawImgMonoBmp(280, 10, 256, 256, ImgHW);     // Filtré   (droite)
}

// =============================================================================
// SÉLECTION DE LA VERSION
// Changer ici entre version logicielle (SW) et matérielle (HW)
// =============================================================================
//   Semaine 1 → My_Function_SW (C pur, mesure de référence)
//   Semaine 3 → My_Function_HW (IP Verilog, mesure accélérée)
// =============================================================================
#define My_Function  My_Function_SW   /* ← Changer ici */

// =============================================================================
// BOUCLE DE MESURE DE PERFORMANCES
// Exécute My_Function MAX_LAP fois et affiche le temps moyen par frame
// =============================================================================
void App_UserLoop(void)
{
    alt_u64 counter;
    float   ImgparSec;
    int     nblap, time;

    while (1) {
        // Démarrage du compteur de performances NIOS2
        PERF_RESET(PERFCOUNTER_BASE);
        PERF_START_MEASURING(PERFCOUNTER_BASE);
        PERF_BEGIN(PERFCOUNTER_BASE, 1);

        nblap = 0;
        do {
            My_Function();
        } while (++nblap < MAX_LAP);

        PERF_END(PERFCOUNTER_BASE, 1);

        // Calcul du temps moyen
        counter   = perf_get_section_time((void*)PERFCOUNTER_BASE, 1);
        time      = (int)((counter / 1000) / MAX_LAP);          // ms par frame
        ImgparSec = (float)50 / ((float)time / 1000.0f);        // images/sec

        printf("1 frame = %d ms | %.2f img/sec\n", time, ImgparSec);
    }
}

// =============================================================================
// MAIN — Initialisation du système et lancement
// =============================================================================
int main()
{
    uint16 Version;

    printf("\n=== Filtre 3x3 N&B — NIOS2/DE1-SoC ===\n");
    printf("    IE.2409 MicroProjets — ISEP 2026\n\n");

    // Initialisation du SoC (LCD, mémoire)
    DE10Sys_Initialize(COLOR_BGR_FOND, &Version);
    printf("LCD IP version = 0x%04X\n", Version & 0x0FFFF);

    // Activation de l'affichage
    DE10Sys_AffiEnable();
    Affi_Pattern();   // Affiche le motif de test initial

    // Boucle principale de mesure
    App_UserLoop();

    return 0;
}

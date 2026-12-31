// Fichier créé par outils/convertir_sons.py : volume (0-127) de chaque son. Un son absent de application/data est remplacé par du silence.
#if __has_include("livre_adp.h")
#include "livre_adp.h"
#else
static const u8 livre_adp[4] = { 0 }; enum { livre_adp_size = 0 };
#endif
enum { VOL_livre = 61 };
#if __has_include("page_g_adp.h")
#include "page_g_adp.h"
#else
static const u8 page_g_adp[4] = { 0 }; enum { page_g_adp_size = 0 };
#endif
enum { VOL_page_g = 37 };
#if __has_include("page_d_adp.h")
#include "page_d_adp.h"
#else
static const u8 page_d_adp[4] = { 0 }; enum { page_d_adp_size = 0 };
#endif
enum { VOL_page_d = 47 };
#if __has_include("choix_adp.h")
#include "choix_adp.h"
#else
static const u8 choix_adp[4] = { 0 }; enum { choix_adp_size = 0 };
#endif
enum { VOL_choix = 32 };
#if __has_include("bouton_adp.h")
#include "bouton_adp.h"
#else
static const u8 bouton_adp[4] = { 0 }; enum { bouton_adp_size = 0 };
#endif
enum { VOL_bouton = 86 };
#if __has_include("bouton2_adp.h")
#include "bouton2_adp.h"
#else
static const u8 bouton2_adp[4] = { 0 }; enum { bouton2_adp_size = 0 };
#endif
enum { VOL_bouton2 = 75 };
#if __has_include("annuler_adp.h")
#include "annuler_adp.h"
#else
static const u8 annuler_adp[4] = { 0 }; enum { annuler_adp_size = 0 };
#endif
enum { VOL_annuler = 104 };
#if __has_include("cran_adp.h")
#include "cran_adp.h"
#else
static const u8 cran_adp[4] = { 0 }; enum { cran_adp_size = 0 };
#endif
enum { VOL_cran = 50 };
#if __has_include("crliste_adp.h")
#include "crliste_adp.h"
#else
static const u8 crliste_adp[4] = { 0 }; enum { crliste_adp_size = 0 };
#endif
enum { VOL_crliste = 20 };
#if __has_include("moins_adp.h")
#include "moins_adp.h"
#else
static const u8 moins_adp[4] = { 0 }; enum { moins_adp_size = 0 };
#endif
enum { VOL_moins = 77 };
#if __has_include("plus_adp.h")
#include "plus_adp.h"
#else
static const u8 plus_adp[4] = { 0 }; enum { plus_adp_size = 0 };
#endif
enum { VOL_plus = 86 };
#if __has_include("echange_adp.h")
#include "echange_adp.h"
#else
static const u8 echange_adp[4] = { 0 }; enum { echange_adp_size = 0 };
#endif
enum { VOL_echange = 48 };
#if __has_include("prendre_adp.h")
#include "prendre_adp.h"
#else
static const u8 prendre_adp[4] = { 0 }; enum { prendre_adp_size = 0 };
#endif
enum { VOL_prendre = 53 };
#if __has_include("poser_adp.h")
#include "poser_adp.h"
#else
static const u8 poser_adp[4] = { 0 }; enum { poser_adp_size = 0 };
#endif
enum { VOL_poser = 23 };
#if __has_include("avis_adp.h")
#include "avis_adp.h"
#else
static const u8 avis_adp[4] = { 0 }; enum { avis_adp_size = 0 };
#endif
enum { VOL_avis = 98 };
#if __has_include("attente_adp.h")
#include "attente_adp.h"
#else
static const u8 attente_adp[4] = { 0 }; enum { attente_adp_size = 0 };
#endif
enum { VOL_attente = 53 };
#if __has_include("btlivre_adp.h")
#include "btlivre_adp.h"
#else
static const u8 btlivre_adp[4] = { 0 }; enum { btlivre_adp_size = 0 };
#endif
enum { VOL_btlivre = 108 };
#if __has_include("btgraph_adp.h")
#include "btgraph_adp.h"
#else
static const u8 btgraph_adp[4] = { 0 }; enum { btgraph_adp_size = 0 };
#endif
enum { VOL_btgraph = 108 };
#if __has_include("touche_adp.h")
#include "touche_adp.h"
#else
static const u8 touche_adp[4] = { 0 }; enum { touche_adp_size = 0 };
#endif
enum { VOL_touche = 21 };

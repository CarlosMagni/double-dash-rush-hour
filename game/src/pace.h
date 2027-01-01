/* How fast each bot drives: a spread-out field, with a pace that drifts during the race. (Comments below are in French.) */
#pragma once
/* A quelle allure roule un kart tenu (network.c), en part de celle du joueur enregistre. Ne depend que du circuit, du numero du kart et du compteur d'images : en ligne, c'est le meme calcul sur les deux Macs. Essai sur le Mac : outils/allure_essai.c */
static f32 partie(f32 x) { return x - (int)x; }
/* g : numero du kart, IA du jeu (1 a 7) et karts en plus (8 et plus) melanges. Le meilleur est au niveau + 2 points, le dernier 12 points derriere, le gros du peloton serre au milieu. La suite du nombre d'or repartit bien quel que soit le nombre de karts. Le meilleur est une des 7 IA, pas la meme d'un circuit a l'autre. */
static f32 allureDe(int g, u32 circuit, f32 niv) { f32 x = 2 * partie((g + 20 - (int)(circuit % 7)) * .618034f + .0214f) - 1; return niv + .02f - .06f * (1 + .45f * x + .55f * x * x * x); }
static f32 onde(f32 x) { x = partie(x); return x < .5f ? x * (.5f - x) * 16 : (.5f - x) * (1 - x) * 16; }
static f32 sommeOnde(f32 x) { int b = (x = partie(x)) >= .5f; if (b) x -= .5f; x = x * x * (4 - 16 * x / 3); return b ? 1 / 3.0f - x : x; }   /* integrale d'onde depuis 0 */
/* Chemin fait, en images du tour enregistre, t images apres le depart. L'allure respire de deux points au plus, en 25 et 60 secondes : c'est son integrale qui s'ajoute, jamais une allure changee qu'on multiplierait par tout le temps ecoule (le kart sauterait). */
static f32 cheminDe(int g, u32 circuit, f32 niv, f32 t) {
    f32 c = allureDe(g, circuit, niv) * (t <= 0 ? 0 : t < 150 ? t * t / 300 : t - 75), a = partie(g * .7548777f), b = partie(g * .5698403f); if (t <= 150) return c; t -= 150;
    return c + .012f * 1500 * (sommeOnde(a + t / 1500) - sommeOnde(a)) + .008f * 3700 * (sommeOnde(b + t / 3700) - sommeOnde(b));
}

// =====================================================================
//  Boîtier pour la carte JLCPCB 'Affiche LED ESP32 v3' 14 zones (138 x 186,5 mm + rails JLCPCB de 5 mm sur chaque côté)
//  Carte : PCB assemblé JLCPCB, 4 trous M3 à 4 mm des coins
//  Imprimer en PETG ou ASA (pas de PLA : les MOSFETs chauffent)
//  Rendu :  openscad -D 'piece="base"'      -o boitier_base.stl     boitier_affiche_led.scad
//           openscad -D 'piece="couvercle"' -o boitier_couvercle.stl boitier_affiche_led.scad
// =====================================================================

piece = "ensemble";      // "base", "couvercle" ou "ensemble" (aperçu)
pattes = true;           // pattes de fixation sur les grands côtés

/* ---------- carte ---------- */
carte_x   = 138;         // largeur du PCB
carte_y   = 186.5;       // longueur
carte_ep  = 1.6;
trou_bord = 4;           // centre des trous de fixation M3 à 4 mm des bords
entretoise_h = 6;        // hauteur des plots sous la carte
// fentes d'isolation du PCB, en coordonnées boîtier (y = carte_y - y_PCB ; y=0 côté bornier Z8-Z14)
barrieres_h = [71.5, 115];     // 2 fentes horizontales, x 44 → 125
barriere_v_x = 40;             // fente verticale sous le HLK-5M05, y 83,5 → 107,5

/* ---------- boîtier ---------- */
rail     = 5;            // supports (rails) ajoutés par JLCPCB autour de la carte ; 0 s'ils sont retirés
jeu      = 8.5 + rail;   // côtés gauche/droit : du bord de la carte (sans rails) à la paroi = rails + 8,5 mm (colonnes de vis 8 x 8)
marge_pe = 10;           // côtés avant/arrière (presse-étoupes) : 1 cm de plus pour la place des fils
jeu_y    = jeu + marge_pe;

/* ---------- vis M3 + inserts laiton ---------- */
insert_d = 4.0;          // perçage pour insert M3 à chaud (Ø ext. ≈ 4,2–4,6 mm) : ajuster selon tes inserts
insert_h = 5.7;          // longueur de l'insert (prévoir 1 mm de plus dans le perçage)
vis_d    = 3.4;          // passage d'une vis M3
paroi    = 2.5;
fond     = 2.5;
haut_int = 33.5;         // hauteur intérieure : composant le plus haut = HLK-5M05 (18 mm) sur la carte posée à 8,5 mm → 28 mm ; 8 mm de marge sous le couvercle
rayon    = 4;            // arrondi des angles extérieurs
ep_couv  = 3;

int_x = carte_x + 2*jeu;
int_y = carte_y + 2*jeu_y;
ext_x = int_x + 2*paroi;
ext_y = int_y + 2*paroi;
ext_z = fond + haut_int;

/* ---------- ouvertures ---------- */
// perçage selon la taille du presse-étoupe (filetage PG + 0,3 mm de jeu)
function pg(t) = t == 7 ? 12.8 : t == 9 ? 15.5 : t == 11 ? 18.9 : t == 13.5 ? 20.7 : t == 16 ? 22.8 : t == 19 ? 24.6 : 0;
pg_secteur = 7;                // cordon secteur Ø 3–6,5 mm → PG7 (PG9 si le câble fait plus de 6,5 mm)
pg_fils    = 11;               // faisceau de fils des zones → PG11 (serrage 5–10 mm) ; PG13.5 (6–12 mm) si le faisceau dépasse 10 mm
pe_secteur_d = pg(pg_secteur);
pe_fils_d    = pg(pg_fils);
// paroi arrière (côté bornier secteur + Z1-Z7) : câble secteur à gauche, fils Z1-Z7 au milieu
// paroi arrière (côté bornier secteur) : cordon secteur seul, en face du bornier L/N
pe_arriere_x = [paroi + jeu + 14.5];          // centré entre les bornes L et N
// paroi avant (opposée au secteur) : les 2 gaines de fils des zones.
// À gauche : Z1-Z7, dont les fils remontent le long de la paroi gauche (zone haute tension) jusqu'aux borniers du haut.
// Au milieu : Z8-Z14, en face des borniers du bas.
pe_avant_x   = [31, 68];                      // les 2 à gauche, 7 mm (PG13.5) à 11 mm (PG11) entre les écrous
pe_z = fond + haut_int / 2;      // au milieu de la hauteur : l'écrou (Ø 26 mm PG11, 30 mm PG13.5) tourne librement ; lèvre du couvercle entaillée             // axe des 2 presse-étoupes de fils : bas, les borniers sont à plus de 15 mm de la paroi
pe_secteur_z = pe_z;       // axe du presse-étoupe secteur : assez bas pour que le faisceau Z1-Z7 passe au-dessus de son écrou
bouton_y = paroi + jeu_y + (carte_y - 88); bouton_d = 12.4;   // bouton Ø12 mm, paroi droite, en face du bornier BOUTON
bouton_z = fond + 25;           // au-dessus du bornier BOUTON (≈ 20 mm) ; la lèvre du couvercle est entaillée à cet endroit
// bandes chaudes (MOSFET + résistances ballast), en coordonnées boîtier
chaud_y = [carte_y - 40, carte_y - 14, 14, 40];            // [y0,y1] rangée Z1-Z7 puis [y0,y1] rangée Z8-Z14
// pontets pour serre-câbles (faisceau Z1-Z7) : axe du faisceau à ≈ 26 mm du fond, sous la lèvre du couvercle
pontet_z = fond + 18.5;
pontets_gauche  = [30, 82, 120, 158];                       // positions y le long de la paroi gauche (entre les aérations)
pontets_arriere = [50, 84, 105.5, 126.5];                  // positions x le long de la paroi arrière, entre les borniers (les fils descendent librement)

$fn = 48;

module rond_rect(x, y, z, r) {
    hull() for (i = [r, x - r], j = [r, y - r]) translate([i, j, 0]) cylinder(r = r, h = z);
}

// positions des colonnes de vis du couvercle (coins intérieurs)
colonnes = [[paroi + 4, paroi + 4], [ext_x - paroi - 4, paroi + 4],
            [paroi + 4, ext_y - paroi - 4], [ext_x - paroi - 4, ext_y - paroi - 4]];

// positions des plots de la carte
c0 = [paroi + jeu, paroi + jeu_y];
plots = [for (i = [trou_bord, carte_x - trou_bord], j = [trou_bord, carte_y - trou_bord]) c0 + [i, j]];

module base() {
    difference() {
        union() {
            difference() {
                rond_rect(ext_x, ext_y, ext_z, rayon);
                translate([paroi, paroi, fond]) cube([int_x, int_y, haut_int + 1]);
            }
            // colonnes de vis du couvercle (insert laiton M3 en haut)
            for (c = colonnes) translate([c[0] - 4, c[1] - 4, 0]) cube([8, 8, ext_z]);
            // plots de la carte
            for (p = plots) translate([p[0], p[1], 0]) cylinder(d = 8, h = fond + entretoise_h);
            // nervures d'isolation sous les fentes BT/HT
            for (y = barrieres_h) translate([paroi + jeu + 46, paroi + jeu_y + y - 0.75, 0])
                cube([77, 1.5, fond + entretoise_h - 0.8]);
            translate([paroi + jeu + barriere_v_x - 0.75, paroi + jeu_y + 85, 0])
                cube([1.5, 21, fond + entretoise_h - 0.8]);
            // pontets pour serre-câbles : maintien du faisceau Z1-Z7 le long des parois gauche puis arrière
            for (y = pontets_gauche) translate([paroi, y + 3.75, pontet_z]) pontet(0);
            for (x = pontets_arriere) translate([x + 3.75, ext_y - paroi, pontet_z]) pontet(270);
            // pattes de fixation sur l'affiche (petits côtés gauche/droite, pour tenir sur un plateau de 220 mm)
            if (pattes) for (y = [ext_y * 0.2, ext_y * 0.8], s = [0, 1])
                translate([s ? ext_x : 0, y, 0]) rotate([0, 0, s ? 180 : 0]) patte();
        }
        // inserts laiton M3 (posés au fer à souder) + dégagement pour la pointe de la vis
        for (c = colonnes) translate([c[0], c[1], ext_z - insert_h - 1]) cylinder(d = insert_d, h = insert_h + 2);
        for (c = colonnes) translate([c[0], c[1], ext_z - insert_h - 8]) cylinder(d = 3.2, h = 8);
        for (p = plots) translate([p[0], p[1], fond + entretoise_h - insert_h - 1]) cylinder(d = insert_d, h = insert_h + 2);
        for (p = plots) translate([p[0], p[1], 1]) cylinder(d = 3.2, h = 10);
        // presse-étoupes : paroi arrière (secteur) et paroi avant (les 2 gaines de fils des zones)
        translate([pe_arriere_x[0], ext_y + 1, pe_secteur_z]) rotate([90, 0, 0]) cylinder(d = pe_secteur_d, h = paroi + 2);
        for (x = pe_avant_x) translate([x, -1, pe_z]) rotate([-90, 0, 0]) cylinder(d = pe_fils_d, h = paroi + 2);
        // bouton poussoir (paroi droite, côté basse tension)
        translate([ext_x - paroi - 1, bouton_y, bouton_z]) rotate([0, 90, 0]) cylinder(d = bouton_d, h = paroi + 2);
        // aérations basses sur les côtés, en face des deux rangées de MOSFET
        for (s = [0, 1], b = [0, 1], k = [0 : 3])
            translate([s ? ext_x - paroi - 1 : -1, paroi + jeu_y + chaud_y[2*b] + 1 + k * 7, fond + 8])
                cube([paroi + 2, 2.2, 20]);
        // marquages intérieurs (fond)
        translate([paroi + jeu + 4, paroi + jeu_y + 6, fond - 0.6]) linear_extrude(1)
            text("HT 230V", size = 6, font = "Liberation Sans:style=Bold");
        translate([paroi + jeu + 4, ext_y - paroi - jeu_y - 12, fond - 0.6]) linear_extrude(1)
            text("HT 230V", size = 6, font = "Liberation Sans:style=Bold");
        translate([paroi + jeu + 92, paroi + jeu_y + 90, fond - 0.6]) linear_extrude(1)
            text("BT 5V", size = 6, font = "Liberation Sans:style=Bold");
    }
}

// pontet : bloc collé à la paroi, percé d'une fente verticale pour un serre-câble de 2,5 à 3,6 mm
module pontet(a) {
    rotate([0, 0, a - 90]) translate([0, 0, 0]) difference() {
        hull() {
            cube([7.5, 6, 10]);
            translate([0, 0, -6]) cube([7.5, 0.1, 0.1]);     // chanfrein sous le bloc : imprimable sans support
        }
        translate([1.35, 2.2, -7]) cube([4.8, 2.2, 20]);     // fente du serre-câble
    }
}

module patte() {
    difference() {
        hull() {
            translate([-0.1, -8, 0]) cube([0.1, 16, 4]);
            translate([-9, 0, 0]) cylinder(r = 6, h = 4);
        }
        translate([-9, 0, -1]) cylinder(d = vis_d, h = 6);     // vis M3 (écrou ou insert côté enseigne)
    }
}

module couvercle() {
    j = 0.35;   // jeu d'emboîtement
    difference() {
        union() {
            rond_rect(ext_x, ext_y, ep_couv, rayon);
            // lèvre d'emboîtement (interrompue aux coins à cause des colonnes)
            difference() {
                translate([paroi + j, paroi + j, ep_couv]) cube([int_x - 2*j, int_y - 2*j, 4]);
                translate([paroi + j + 1.6, paroi + j + 1.6, ep_couv - 1]) cube([int_x - 2*j - 3.2, int_y - 2*j - 3.2, 6]);
                for (c = colonnes) translate([c[0] - 4.6, c[1] - 4.6, ep_couv - 1]) cube([9.2, 9.2, 6]);
                // entailles pour les écrous des presse-étoupes (avant et arrière)
                for (x = concat(pe_avant_x, pe_arriere_x)) translate([x - 17, -1, ep_couv - 1]) cube([34, ext_y + 2, 6]);
                // entaille pour l'écrou du bouton (couvercle retourné : y_couvercle = ext_y - y_base)
                translate([ext_x - paroi - 4, ext_y - bouton_y - 10, ep_couv - 1]) cube([5, 20, 6]);
            }
        }
        // vis M3 fraisées
        for (c = colonnes) translate([c[0], c[1], -1]) {
            cylinder(d = vis_d, h = ep_couv + 2);
            cylinder(d1 = 6.8, d2 = 3.4, h = 2.0 + 1);
        }
        // fentes d'aération au-dessus des MOSFETs et des résistances ballast (2 rangées)
        for (b = [0, 1], k = [0 : 6]) {
            // couvercle retourné : y_couvercle = ext_y - y_base
            translate([paroi + jeu + 50.9 + k * 10.5, ext_y - (paroi + jeu_y + chaud_y[2*b + 1]), -1])
                cube([2.2, chaud_y[2*b + 1] - chaud_y[2*b], ep_couv + 2]);
        }
        // avertissement gravé (face extérieure = face posée sur le plateau, texte en miroir)
        translate([ext_x / 2, ext_y / 2, -0.01]) mirror([1, 0, 0]) linear_extrude(0.8)
            text("DANGER 230 V - débrancher avant d'ouvrir", size = 4.5, halign = "center",
                 font = "Liberation Sans:style=Bold");
    }
}

if (piece == "base") base();
else if (piece == "couvercle") couvercle();
else {
    base();
    translate([0, 0, ext_z + 25]) translate([0, ext_y, ep_couv]) rotate([180, 0, 0]) couvercle();
    // carte (aperçu)
    %translate([c0[0], c0[1], fond + entretoise_h]) cube([carte_x, carte_y, carte_ep]);
}

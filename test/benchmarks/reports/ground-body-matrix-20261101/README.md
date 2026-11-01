# Ground : la matrice corporelle conserve deux refus

1er novembre 2026, ARCH-001/KIN-001 ; source fonctionnelle `62bd52f29`.
Diagnostic privé, **qualification étendue non acquise**. Les48 anciens parcours
aux modes0/7/8 restent une qualification distincte de polylines.

| Catégorie, trois variantes par OS | Windows | Linux |
| --- | ---: | ---: |
| Sphère via le factory existant | 3/3 | 3/3 |
| Capsule fine | 3/3 | 3/3 |
| Capsule large | 3/3 | 3/3 |
| Masse / amortissement | 2/3 | 2/3 |
| Gravité oblique constante | 3/3 | 2/3 |
| Total d’allers-retours réellement terminés | **14/15** | **13/15** |

Chaque catégorie utilise les mêmes couples explicites échelle/mode :
0,5/`linear`(0),1/`cubicHermite`(1),2/`gradientDescentNaturalSpline`(11).
Cela exerce les vrais modes cubiques, sans isoler statistiquement mode et échelle.
Capsule fine : rayon×0,5/hauteur cylindrique×1,5 ; large : rayon×1,5/hauteur×0,25.
Masse/amortissement :3/0,37/0,125,320/0,5. La gravité oblique est configurée
avant capture ; ce n’est pas une perturbation après publication.
Les cas inversent les axes/sens selon leurs entrées conservées. Même barrière,
budgets81 920 000 crédits par épisode,2048 ticks/jambe,prévision32 et8+64
pas terminaux. Aucun défaut, seuil, contrat Native/C/Java ou algorithme changé.
La sphère utilise le cas demi-hauteur nulle déjà supporté par Jolt ; aucune
nouvelle API de forme ([contrat du factory](https://jrouwe.github.io/JoltPhysics/class_capsule_shape_settings.html)).

## Ce qui refuse exactement

- Masse3/sans amortissement,échelle0,5,linéaire : refus de commande à
  l’aller après390 updates, sur les deux OS.940 évaluations natives,aucune
  faisable ; meilleure violation0,00046889843531502885. Aucune intégration
  finale ni application de ce candidat ; la source reste intacte.
- Gravité oblique,échelle2,mode11 : retour Linux refusé au tick107,481
  updates totales.922 évaluations dont148 admissibles dynamiquement,aucune
  admise spatialement. Windows termine ce même jeu d’entrées. Ce fait ne
  démontre ni une erreur de Jolt ni une impossibilité physique générale.

Le premier cas ne demande pas de prévision sur les pas372–390.
Le second la demande aux pas102–107 ; elle refuse après4,3,2,2,2,1 pas,
et l’anticipation ne préserve pas la continuation. Deux mécanismes distincts
doivent donc être examinés : déclenchement fondé sur l’espace, puis efficacité
du freinage anticipé physique. Un pas admissible n’est pas une preuve de
continuation future ; les refus restent obligatoires.

## Deux hypothèses éliminées, sans intégration du prototype

1. Une recherche de faisabilité supplémentaire depuis l’offre inverse du
   backend utilise la capture et la contrainte originales, sans déplacer le
   World. Sur le premier refus,933 évaluations donnent encore une violation
   positive0,00047281203372606808 ; sur le second,909 évaluations sous la même
   porte spatiale donnent1,0486879415801763e-6. Pas de témoin admissible trouvé.
   La première sonde utilisait une pénalité spatiale finie ; elle est conservée
   séparément et remplacée pour le diagnostic exact par l’infini du propriétaire.
   Une recherche finie infructueuse ne prouve **pas** l’infaisabilité.
2. Demander systématiquement le même préfixe32 est insuffisant. Les deux
   groupes Windows atteignent leur timeout de120s : résultats inconclusifs.
   Linux termine ces groupes en échec : la masse faible reste au plafond2048
   de l’aller ; un ancien succès sous gravité oblique devient un plafond au
   retour ; le refus spatial mode11 au tick107 demeure. Les crédits culminent
   à29 333 687, sous le plafond inchangé, avec une régression de progression.
   Ce prototype est retiré ; aucun compteur, horizon ou timeout élargi.

Les cinq CTests de matrice restent dans le **patch d’investigation non intégré**,
avec leurs assertions de réussite et les échecs originaux : ils ne sont ni
désactivés ni présentés comme verts. Le patch complet
[`body-qualification.patch`](body-qualification.patch) s’applique à `62bd52f29`
et ajoute le scope ciblé `lab-ground-body`. Les snapshots,commandes et logs
permettent de reproduire chaque phase ; le hash du binaire de la sonde initiale
n’avait pas été enregistré, cette limite de provenance est explicite.
La configuration de fixture est qualifiée séparément avant intégration.

## Lecture et suite

![Résultats et sources réellement observées](body-refusals.png)

Vert/bleu : Windows/Linux, trois variantes par catégorie. Traits : positions
physiques observées sur la jambe en échec ; croix : source du pas refusé ; gris :
obstacle de fixture. Axes XY normalisés par l’échelle, mêmes bornes ; aucune
trajectoire idéale ou commande refusée appliquée. Rendu inspecté, depuis les
CSV natifs et le lecteur de champs de `tools/visualization`.

Prochaine action : qualifier un contrat de continuation physique avant la
publication du pas, en réutilisant les propriétaires actuels de prévision,
freinage,source et crédits ; démontrer le mécanisme générique sur ces deux
captures et rejouer les48 parcours historiques. Ne pas multiplier les retries
ou transposer un résultat cinématique en certificat de contacts. Dense,actions,
autres formes et mutations restent ouverts. **128/222,11 tickets actifs** ;
aucune case ni ticket clos par cette investigation.

Les preuves sont dans `evidence.tar.xz`, indexées et vérifiées par `archive.json` ;
`results.json` conserve les résultats de toutes les phases. Les arbres configurés
sont réutilisés,aucune copie SDK/binaire. Le scratch Windows a été observé à
17 558 411 octets, dépassant son estimation16MiB ; compression vérifiée immédiate
à6 790 345 octets puis retrait après archivage. Ce dépassement n’est pas présenté
comme un respect du plafond ; les prochains lots compressent les phases fermées
avant d’en lancer une autre. Voir `storage.json` pour les relevés finaux/WSL.

# Parcours Ground avec tentative World privée

31 octobre 2026 — ARCH-001/KIN-001 ; référence `4e7bedc5`.

**Le protocole physique fonctionne sur les pas appliqués ; les parcours privés
restent incomplets.** Les 48 allers-retours par OS finissent avec un code1.
Aucune arrivée n’est fabriquée, aucune case de `remaining` n’est close.

![Résultats natifs et stagnation observée](outcomes.png)

Windows : barre de gauche ; Linux : barre hachurée de droite. Orange : ajustement
refusé, violet : support refusé, gris : plafond de pas. À droite, les300 dernières
observations du cas plat4 Windows restent au-delà du rayon0,2m de sa fixture.

## Composition et périmètre

La [fixture livrée séparément](../ground-world-fixture-20261031/README.md),
`ground_world_fixture.h`, partage la préparation du test historique : mêmes
triangles, GroundBuildSettings, corps, réglages de mouvement/suivi, destinations
et permission de sommeil. Le bloc extrait est identique hors espaces/commentaires ;
les propriétaires vivent pendant le callback synchrone, qui ne doit pas les
emprunter dans son résultat. Aucun réglage de production ou défaut ne change.

`ground_attempt_journey.h` est un consommateur **de test privé** :

- Intent : `NavigationEngine::navigate` prépare la route depuis l’ancre observée.
- Candidate : la feuille de cette route alimente le contrôleur existant ;
  `driveMovementStep` utilise son rollout physique fermé, sans mutation du World.
- Certificate : le contrôle dynamique natif et le support de la feuille restent
  chez leurs propriétaires ; le read-set physique de l’Attempt reste obligatoire.
- Admission : permission explicite et source revalidée avant l’unique application.
  Le checkpoint du curseur local est engagé après le reçu physique réussi.
- ExecutionAuthority : le World original avance réellement le corps. Aucun autre
  exécuteur, World restauré, reset de pose/vitesse ou acquittement inventé.

Ce probe ne raccorde pas encore le modèle au Service/Engine piloté public. Le
curseur testé est privé ; les stratégies de prédiction anticipée, coordinations
denses, perturbations complètes et ports publics ne sont pas qualifiés ici.
Le pas privé utilise explicitement `anticipate=false`, un horizon d’un pas et
une sweep. Le parking reste désactivé : aucune promesse d’arrêt instantané.

Chaque arrivée exige le préfixe natif atteint, la proximité réelle, la vitesse
physique nulle et sa différence arrière nulle. La seconde destination conserve
le même corps. Un refus arrête la tentative ; aucune recherche/replanification
ou commande alternative n’est appliquée implicitement.

## Résultats conservés

Quatre familles, chacune12 variantes : échelles0,5/1/2, deux axes et deux sens.
Pas1/64s,2048 pas maximum par trajet, capsule du scénario historique ; trois
modes de préparation existants, aucun mode ajouté. Même résultat terminal par OS :

| Famille | Ajustement refusé | Support refusé | Plafond | Allers-retours |
| --- | ---: | ---: | ---: | ---: |
| Plat, linéaire | 3 | 0 | 9 | 0/12 |
| Obstacle, linéaire | 2 | 6 | 4 | 0/12 |
| Obstacle, mode7 | 10 | 2 | 0 | 0/12 |
| Obstacle, mode8 | 10 | 0 | 2 | 0/12 |

Un aller plat aboutit réellement ; son retour plafonne. **35400 applications
réelles par OS** reproduisent exactement la position/ancre, la vitesse et
l’accélération prévues. Toute divergence aurait déclenché une exception avant
le résultat de parcours. La recherche n’est donc plus évaluée par une simple
comparaison de consigne et vitesse prédite.

Pour chaque refus,730 contrôles sont sondés sur la même capture, avec le même
contrat natif de limites et le même support. Ces sondages ne touchent pas le World
et ne remplacent jamais le candidat refusé. Un témoin admissible et supporté
existe pour **15 des25 refus d’ajustement** et pour les huit refus de support.
L’absence de témoin dans les dix autres cas ne prouve pas l’infaisabilité. Un
contrôle ponctuellement admissible ne prouve pas non plus un trajet complet.
Ces résultats désignent la sélection/admissibilité des candidats comme prochaine
frontière à examiner ; ils ne prouvent pas que le modèle de contact serait
universellement substituable ni que CBS expliquerait ces refus individuels.

Un ledger d’épisode cumule les captures, évaluations, revalidations et applications
sur les deux trajets. La fixture quote20000 opérations par slot de pas, soit
81920000 au total ; ce n’est pas un grant renouvelé par tentative ni un nouveau
défaut SDK. Aucun cas n’épuise ce plafond. Les tentatives possèdent et libèrent
leurs octets ; aucune pool de workers par tick n’est revendiquée comme optimisée.
Devis déclaré :16805121 octets Windows/16805281 Linux, dont l’arène historique
16MiB ; le World vivant, pools dynamiques, piles et RSS restent exclus.

Les43/48 CSV sont identiques entre OS après normalisation des seules fins de ligne.
Les cinq autres sont conservés sans arrondir leurs différences : composantes de
position jusqu’à2,87e-6m, vitesse jusqu’à5,328e-5m/s ; un cas utilise2995 opérations
Windows contre2991 Linux. Les différences exactes et le coût transitoire figurent
dans `qualification.json`. Aucun gain CPU ou déterminisme global n’est annoncé.

## Non-régression et revue

Les deux seuls CTests modifiés, branche et Ground physique, passent sous Windows
et Linux. Les replays finaux restent ciblés : Ground après correction de ses
includes, puis branche seule après durcissement du parseur de diagnostic. Les
stdout historiques sont identiques aux preuves vérifiées du commit de référence ;
les12 CSV plats par OS sont identiques octet par octet. Les anciens préparateurs
Ground7/8 gardent chacun12/12 allers-retours par OS, incluant leurs assertions de
maintien et de sommeil. Ces succès historiques ne remplacent pas les96 échecs
privés. Aucun Java, Studio, Recast ou benchmark général n’est lancé.

Deux unités de référence et les quatre unités finales passent chacune les revues
stricte et cognitive. Les premiers includes inutiles/manquants et le diagnostic
artificiel `pragma once` d’un header compilé comme fichier principal sont conservés.
La revue isolée des headers désactive seulement ce dernier diagnostic de compilation ;
les checks du dépôt restent actifs. Trois refus d’identité numérique et un rejeu
exact du refus original sont vérifiés par OS avec le binaire final. Le rendu
Python est exécuté et son image inspectée ; aucune campagne Python globale.

Le premier lancement de référence sans PATH MinGW a été interrompu ; sa compilation
concurrente avait rencontré un verrou d’exécutable. Ces échecs ne sont pas des passes.
Le build existant a été réutilisé. Le pilote initial retournait encore0 pour
l’achèvement du diagnostic : il est exploratoire, exclu de la qualification ;
le CLI conservé retourne1 pour tout parcours incomplet/refusé. Le premier
comparateur inter-OS supposait à tort un coût identique : son échec et les quatre
opérations d’écart restent conservés. Le collector repris copiait des sorties
Admission non sélectionnées et un Ground périmé ; ces doublons ont été vérifiés
contre leurs originaux puis retirés, et le collector corrigé. Aucun test Admission
n’a été lancé dans ce lot.

## Reproduction et suite

Depuis le build configuré, feedback ciblé :

```text
python tools/test/development.py --scope lab-physics-branch --scope lab-ground-physics --build build/Windows/editor
```

Diagnostic individuel explicite ; ce cas retourne1 au refus233 :

```text
build/Windows/editor/test/lab/rgn.lab-physics-branch.exe --ground-attempt <sortie> 7 4 1
```

Arguments : sortie possédée, identité de smoothing, index0..11, obstacle0/1.
Les index regroupent les trois échelles, puis axe/sens. Les commandes exactes,
versions de source, devis, refus et traces sont dans l’archive vérifiée indexée.
Les scripts de campagne sont des preuves ponctuelles, pas de nouvelles entrées SDK.

Suite ARCH-001/KIN-001 : isoler l’admissibilité des candidats du calcul de coût
à leur frontière partagée, reproduire d’abord les témoins de refus, puis qualifier
l’achèvement physique. Préserver les anciens modes et leurs parcours ; ne pas
élargir la tolérance, ajouter de retry implicite ou traiter les cas par identité.
Ensuite seulement : perturbations, composition dense et raccord service/ports.
Compteur128/222,11 tickets actifs ; aucune capacité publique de contact/parking.

## Stockage clos

Le scratch final Windows de54330757 octets logiques (575 fichiers) est vérifié
fichier par fichier puis retiré ; archive dédupliquée2672252 octets, image122676
octets. Les62729871 octets de copies non sélectionnées/périmées du collector
avaient été vérifiés puis retirés séparément. Linux : scratch final absent,
48741 octets de cache de police reconstructible retirés ; aucune prétention de
relire tout l’ancien `/tmp` disparu entre invocations. Builds configurés et
références existantes conservés ; aucune copie SDK, objet ou exécutable archivé.

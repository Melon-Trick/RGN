# Transaction collective Studio : préparation jusqu’à l’exécution

Qualification ciblée du 21 octobre 2026, PLAN-001 / ARCH-001. Le consommateur
C++ `Runner::prepareStationaryCohort` compose les noyaux existants : capture
native possédée, guidance/certificat continus, table privée, capture de
continuation avant installation, revalidation, swaps atomiques, puis l’unique
exécuteur natif. Aucune physique ou recherche parallèle n’est recopiée dans Studio.
Voir le [contrat](../../../../docs/studio_stationary_cohort.md).

## Cinq catégories de preuves

1. **Comportement et atomicité.** Douze variations échelle/rotation/ordre,
   sept refus tardifs, quatre capacités mémoire, mutations des callbacks et
   exceptions étrangères ; aucun préfixe publié. L’observation physique complète
   conserve orientation/support fixes. Les tests de l’ancien adaptateur conservent
   ses marges par défaut et couvrent l’override explicite des occupations fixes.
2. **Consommateur réel et rapports.** Deux routes Recast se terminent sous chacun
   des deux modes d’intention ordinaires, quatre arrivées par passage de la suite.
   Le reçu de grant et le statut runtime sont sérialisés ; reset retire l’ancien
   reçu. Les échecs initiaux de statut et de mode sont conservés. L’image issue des
   observations natives a été inspectée : traits = poses exécutées, bandes =
   occupations réservées, ronds = départs, étoiles = arrivées. La vitesse est une
   différence finie des traces, pas une seconde intégration de physique.
3. **Anciens consommateurs.** Campagne Windows : 37 contrats sur 38 passent ;
   son seul échec de frontière a motivé le déplacement du composite hors du
   package de politiques d’arrivée. Le retour court après réparation passe 5/5,
   avec les deux modes ordinaires. La campagne Linux couvre les mêmes 38 contrats
   (rapporteur au lieu du desktop), corpus Recast édités aller/retour compris.
   Neuf replays historiques comparent strictement les faits hors temps CPU ; les
   refus existants restent des refus. Ces preuves ne sont pas une nouvelle
   qualification globale de tous les tests Studio ou de performance CPU.
4. **Architecture et suppression.** Le composite appartient à
   `coordination/cohorts`, avec une frontière automatique contre les consommateurs
   Runner/Application et les backends concrets. Le garde arrival-policy conserve
   son interdiction de dépendre du composite. Les copies privées de preview et
   filtre de capacités sont remplacées par les services partagés ; le helper de
   pose local est retiré. Recherche CMake/CI/scripts/docs/tests et archive liée :
   aucune référence au chemin abandonné, une seule unité compilée du composite.
   Les anciens modes encore consommés et les outils optionnels ne sont pas morts.
   Clang strict, clang-tidy et complexité couvrent les unités du lot ; les dettes
   héritées de sérialisation/stepFrame restent sous ARCH-001, sans seuil relevé.
5. **Mémoire et limites.** Memcheck couvre les douze variantes de transaction,
   sept refus tardifs et quatre capacités. Le passage complet avec Runner s’arrête
   sur une instruction AVX Jolt non reconnue par Valgrind3.22 (SIGILL) ; son échec
   est conservé, sans qualification mémoire de ces deux consommateurs Recast.
   Le client mémoire appelle les fonctions de test existantes et lie les archives
   entières, sans remplacer d’objet de production. Les refus d’admission libèrent le ledger ; 15 502 allocations sont libérées,
   sans erreur Memcheck dans ce périmètre. Métadonnées,
   préparation, exécution et previews sont admises ; table et miroirs de points
   hôtes gardent leurs plafonds publics séparés, hors du ledger de préparation.
   Aucun contrat RSS/transversal ou gain CPU n’est revendiqué. Le SDK natif et son
   ABI1.137 ne changent pas ; les 21 benchmarks et C++/C/Java restent qualifiés par
   le [lot natif précédent](../cohort-departure-grid-20261021/README.md), sans
   relancer une campagne inchangée pour ce seul adaptateur hôte.

## Résultat réel restant et suite

Le pilote forward à 64 acteurs utilise le pipeline réel, les archives liées
entières et un grant de test explicitement construit à partir des capacités
existantes. Aucun corps, mode de scène ou marge n’est réécrit. Il **refuse son
budget**, après 1 594 pas prévisionnels et 2 080 contrôles de certificat, sans
publication ni arrivée ; le checkpoint de bytes n’est pas un pic. Le plafond
individuel d’intention réutilisé par ce pilote n’établit pas le budget nécessaire
à une cohorte complète. Le diagnostic ne prétend pas isoler la ressource fautive.
Un essai distinct, explicitement diagnostique, double le ledger collectif à
4 Mio et conserve exactement le même refus et les mêmes compteurs ; cela ne
prouve pas à lui seul la cause du refus. Aucune valeur par défaut du produit n’est augmentée.
Ce refus n’est pas un résultat réussi ni la résolution d’un des neuf grands cas.

La permission actuelle est un appel C++ explicite, sans déclenchement automatique.
Grant persisté/contrôle GUI et déclenchement depuis la cohorte réellement arrêtée
restent à composer ; sérialiser tous les acteurs dès le départ n’est pas une
qualification de réparation tardive. Les inconnus mobiles, actions/modèles,
trafic et physique hôte approximative ne sont pas couverts par ce contrat.
`remaining` reste ouvert, sans nouvelle case cochée ni relance du chantier CBS.

Rejeu du retour court :

```sh
python tools/test/development.py --scope stationary-cohort-publication --build build/Windows/editor
python test/benchmarks/reports/studio-cohort-publication-20261021/verify.py --current
```

Les recettes des campagnes élargies, revue, mémoire et comparaisons sont dans
`evidence.zip`. Les entrées/hashes et les échecs initiaux y sont conservés ; la
qualification décrit les verdicts réels et exclut le fichier utilisateur protégé.

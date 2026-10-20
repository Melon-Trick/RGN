# Préparation ordonnée dans Studio — 20 octobre 2026

Studio peut demander la préparation native d’un mouvement parmi des comportements
explicitement autorisés, dans l’ordre choisi. La permission est absente par défaut.
Le consommateur utilise le SDK C++ livré dans `a43e23e2` ; il ne recopie aucun
algorithme dans l’éditeur. Le contrôleur initial sélectionné est transféré sous
admission mémoire, puis publié avec tout son groupe après les dernières gardes.

Ce lot qualifie ce **contrat optionnel**, pas la livraison des neuf grands cas
Ground. Les refus de ces cas restent ouverts ; aucun plafond n’est augmenté.

## Cinq catégories de validation

1. **Permission et persistance.** Les modes sont des identités explicites et
   ordonnées ; liste absente et liste vide ne sont pas équivalentes. Les identités
   inconnues, flottants, booléens et dépassements entiers sont refusés. La scène
   canonique passe en version 6 ; les versions 1 à 5 restent lisibles. Un vrai
   ancien lecteur refuse la version 6 au lieu d’ignorer cette nouvelle permission.
2. **Prévision et publication.** Douze variantes combinent échelles, poses et
   ordres. Le contrôleur publié garde l’état initial, son choix natif et une
   prévision rejouable. La configuration d’origine n’est pas réécrite. Révocation
   et changement d’ordre depuis le dernier oracle empêchent toute publication.
   La permission capturée reste possédée pendant plusieurs frames de freinage.
3. **Crédits et ownership.** Freinage, essais et membres partagent un seul quota
   de pas de prévision issu de la configuration existante, sans remise à zéro.
   Mémoire insuffisante, un seul pas disponible et refus d’un membre ultérieur
   abandonnent tout le groupe préparé. La nouvelle copie du contrôleur est admise
   avant libération de l’ancienne. Memcheck libère les 2 707 allocations ; zéro
   octet retenu, zéro erreur et aucune suppression.
4. **Consommateurs et architecture.** Douze contrats passent sur Windows et douze
   sur Linux ; trois contrats de corpus externe supplémentaires passent par OS.
   Le desktop Windows est compilé, sans qualification GUI interactive. Cinq unités
   passent la revue Clang 22 configurée. La fixture commune est extraite sans
   recopier son comportement ; sélection, préparation, transport et présentation
   restent dans leurs propriétaires. Le SDK, l’ABI et Java sont inchangés par ce lot.
5. **Grands refus conservés.** Les six replays Linux de 3 600 pas conservent les
   26/15/21 arrivées et passent leur audit physique. **Cela ne suffit pas à qualifier
   leur progression :** quatre comparaisons historiques perdent des états au repos.
   Sur le cas inversé sans fin de cohorte, la référence binaire actuelle du même OS
   donne 52 états au repos, contre 23 avec cette permission ; les deux gardent
   15 arrivées. Le quota partagé de 8 192 pas empêche la publication du groupe
   préparé. Ce refus explicite reste une limite opérationnelle, pas un cas résolu.

![Arrivées natives avec permission explicite](preparation.png)

Bleu : événement d’arrivée ; orange : aucun événement d’arrivée. Même échelle,
aucune trajectoire inventée. Les compteurs de préparation ne sont pas des
arrivées ; le choix d’un freinage n’est pas une destination atteinte.

Le cas avant refuse également avant publication, après huit préparations locales
réussies : un succès local ne permet jamais de publier un préfixe du groupe.
Sur le témoin sans nouvelle permission, le diagnostic privé corrigé lit le
travail de proposition avant scellement :
100 000 paires consommées sur 100 000, 652 127 visites larges, 3 392 appels terrain,
171 expansions enregistrées sur le premier graphe. Le premier diagnostic lisait
à tort les compteurs atomiques encore non scellés et rapportait des zéros ; son
interprétation est rejetée. La prochaine action porte sur le filtre géométrique
partagé, avec les mêmes rayons, réserves et quotas, puis sur la progression collective.

Les traces rouges de persistance, erreurs initiales de compilation et refus du
premier scope Linux avec cible GUI absente sont conservés. Les reçus finaux sont
distincts. `evidence.zip` et `qualification.json` retiennent entrées, sorties,
recettes, empreintes et comparaisons négatives. Le correctif d’admission est livré
séparément dans `65b4ab67`, avec sa régression indépendante.

```text
python test/benchmarks/reports/studio-movement-preparation-20261020/verify.py
python tools/test/development.py --scope studio-movement-preparation --build <build-Windows>
python tools/test/development.py --scope studio-movement-preparation-headless --build <build-Linux>
```

Aucun gain CPU, progrès universel, qualification des 21 benchmarks, pic RSS ou
conformité globale d’architecture n’est revendiqué. Le profil SDK précédent
reste daté dans son propre rapport. `remaining` reste à 108/212 ; PLAN-001 et
ARCH-001 restent partiels.

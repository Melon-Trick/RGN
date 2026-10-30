# Parking physique : capture, repos et réveil sont des contrats distincts

30 octobre 2026 — ARCH-001 / KIN-001. Qualification du raccord natif/Lab par
un seul contrat ciblé, sans changement de production, de configuration ou d'ABI.
Le [pas World séparé](../lab-step-preparation-20261030/README.md) reste inchangé.

![Frontières de maintien et de réveil](outcomes.png)

Chaque catégorie couvre18 variantes par OS : trois échelles, sphère/capsule,
trois intervalles. La ligne « Capture » compte aussi18 contre-exemples physiques
à la réalisation du parking par les seuls contrôles retenus. Ce tableau ne
qualifie pas18 trajets Ground ou une capacité de parking universelle.

## Cinq catégories exécutées

1. **Permission absente.** À partir de deux vrais pas libres du corps, le
   contrôleur est explicitement en freinage. Sans `parkingEnabled`, le modèle
   fourni est appelé et lève une exception de témoin typée ; le progrès du
   contrôleur est conservé. Aucun parking implicite, Update ou arrêt physique
   n'est créé par cette exception. La fixture n'implémente pas de modèle de contact.
2. **Capture native.** Avec une promesse explicite de parking et des seuils
   choisis pour ce test, le natif peut proposer des vitesses linéaire et angulaire
   nulles, conserver la pose, et produire une accélération de capture non nulle.
   Le statut est alors **`advanced`**, avec **zéro évaluation du modèle**.
   Les contrôles antérieurs sont conservés. World n'a pas avancé pendant cette
   préparation. Rejouer uniquement ce contrôle dans le vrai servo produit18/18
   réponses différentes de la vitesse nulle proposée : ce n'est pas une
   implémentation de la promesse de parking. La pose ou vitesse prédite n'est
   jamais copiée dans le corps ni présentée comme une nouvelle observation.
3. **Repos observé.** Un autre World, initialisé au sol physique, reçoit256
   vrais pas à consigne nulle avec permission explicite de sommeil. Le test
   observe activité fausse, vitesse et différence de vitesse nulles avant
   d'appeler le natif. Avec la promesse de parking, le résultat est `parked`,
   sans modèle ni Update. `NavigationDrivenForecast::canHold()` refuse la
   capacité sans promesse, même pour cette observation immobile. Le booléen
   fourni par le caller reste une hypothèse : ces tests ne prouvent pas qu'un
   backend quelconque saura réaliser toutes les futures propositions de parking.
4. **Petite consigne de réveil.** Une consigne horizontale positive égale à
   `epsilon * scale` réveille réellement ce corps, après son repos observé.
   L'ancien snapshot reste endormi par valeur. Une petite norme ou un résultat
   de contact ne transforme pas la consigne non nulle en permission de sommeil.
   Le test ne réécrit ni vitesse ni pose pour simuler le réveil.
5. **Équilibre libre compensé.** Pendant64 vrais pas libres, la consigne est
   calculée depuis la gravité/facteur/amortissement réellement lus pour équilibrer
   le terme gravitationnel du servo existant. Elle reste non nulle et le corps
   reste actif à chaque pas, malgré une position et une vitesse proches de
   l'équilibre dans la précision explicite du test. Zéro contact terrain/obstacle
   est observé. La gravité n'est ni supprimée ni modifiée ; cet équilibre fini
   n'est pas un certificat de contact, un parking réalisé ou un sommeil solveur.

Les préconditions sont publiques et explicites dans la fixture : pas de preview
pour isoler le tick, limites de vitesse/accélération/jerk et seuils de capture
choisis dans les réglages, freinage demandé. Ces valeurs de test ne changent
aucun défaut/budget de production ni les cas Ground bloqués. Les trois intervalles
sont1/128,1/64,1/32 ; les échelles0,5/1/2 et les demi-hauteurs cylindriques0/0,5.

Le certificat de trajectoire de ce composant est une fixture **whole-space**
convexe et immuable : segments finis, rayon fini non négatif. Il ne représente
pas le terrain Jolt, le support Ground, un chemin d'Engine, une réservation,
une action ou une collision corporelle. Les vrais corps Jolt servent seulement
à confronter les observations et les effets du servo aux propositions de parking.
Ne pas présenter ce test comme un nouveau parcours complet de navigation.

## Correction de la documentation et constat d'architecture

Le SDK décrivait trop largement `next.control` comme l'entrée sélectionnée du
modèle. Cette propriété concerne le pas ordinaire effectivement ajusté au modèle.
Le parking peut conserver les anciens contrôles, et une action peut venir d'un
prédicteur hôte. `movement.desiredVelocity` est une réponse prévue ; la réinjecter
dans un autre servo ne conserve pas la proposition. Les18 captures établissent
aussi que `advanced` ne signifie pas nécessairement « un modèle a intégré ce
tick ». `modelSteps` mesure du travail, pas une commande ou un discriminant
d'autorité ; des previews peuvent contribuer à ce compteur.

La [documentation de développement](../../../../docs/sdk_development.md#candidat-de-mouvement-et-réponse-de-lhôte)
est précisée, sans changer les identités ni la sémantique existantes. Un hôte
qui promet le parking doit réaliser la **proposition corporelle complète**,
y compris sa capture ; il ne peut déduire la méthode d'application du seul
statut ou des contrôles conservés. Un hôte réduit à ce servo ne doit pas annoncer
une capacité de parking qu'il ne sait pas tenir. Aucun fallback n'est ajouté.

**Constat restant ARCH-001/KIN-001 :** la provenance de l'actionnement et le
statut d'achèvement sont des informations distinctes. Avant le raccord d'un
exécuteur physique générique, centraliser leur contrat et la sélection de leurs
propriétaires : modèle, capture/maintien/attente promis, action hôte. Préserver
les statuts et comportements existants ; qualifier les transports et refus si
un nouveau fait est exposé. Ne pas utiliser un compteur, une norme ou une liste
de modes copiée par un consommateur comme substitut à ce contrat. Cette preuve
justifie de traiter cette frontière ; elle ne livre pas déjà un nouveau port
de parking, une identité publique ou un modèle de contact.

| Contrat | Propriétaire et limite vérifiée |
| --- | --- |
| Intent | Freinage, configuration et promesse de parking explicites ; aucune capacité tirée du sommeil. |
| Candidate | Contrôleur/modèle natifs préparent sans modifier le World. |
| Certificate | Oracle whole-space de test pour le candidat ; pas de certificat physique déduit. |
| Admission | Le test conserve le refus du modèle sans promesse et l'écart d'une réalisation physique incompatible. |
| ExecutionAuthority | World exécute les vrais pas ; aucune proposition native ne remplace ses observations. |

SOLID : fixture géométrique, témoin de modèle, préparation native et World restent
séparés derrière les contrats existants. La substitution de contrôles à une
réalisation de parking est réfutée, pas déclarée valide sur la base d'un statut.
Les helpers de scénario sont partagés ; aucune logique de test ou identité de
scène n'est introduite en production. Les types du témoin sont locaux aux tests,
sans nouvelle hiérarchie de runtime, bus ou abstraction d'algorithme. Aucun gain
CPU ou optimisation n'est revendiqué.

## Validation et conservation

Seul `development.py --scope lab-agent-body` est lancé sous Windows et Linux,
sur les deux fichiers de la fixture modifiés. Les cinq catégories18/18 et les
anciens contrats du corps passent. Les logs complets `LastTest.log` conservent
les métriques au-delà de la troncature JUnit. Les deux sorties finales ont la
même grille et les mêmes comptes. Aucun autre contrat Ground, Engine/C/Java,
Studio, benchmark ou campagne globale n'est relancé ; les suites antérieures
restent des preuves datées de leurs propres sources.

La revue stricte initiale signale une copie inutile de `Scenario` dans la fixture.
Elle est remplacée par un emprunt const synchrone ; sources et revue initiales
sont conservées. Seul ce même contrat est rejoué après correction. Les revues
stricte et cognitive finales de l'unité agent/body et de son header possédé
passent sous Linux, sans suppression ni relèvement de seuil.

Les caches et leurs toolchains sont réutilisés. Rapports Linux sous `/tmp`,
archive copiée/vérifiée avant retrait du scratch. Le vérificateur relit les
grilles, métriques, JUnit, sources, cohortes et revues, sans refaire la simulation.
Après vérification, seul le scratch du lot est retiré ; archives compactes et
tests permanents sont gardés. Voir `storage.json`, sans gain VHD revendiqué.

Aucune arrivée linéaire ou nouvelle capacité physique n'est déclarée. Aucun
ticket ou case n'est clos : **128/222,94 ouvertes**.

```powershell
python -B -X utf8 test/benchmarks/reports/physical-parking-20261030/verify.py --check-source
```

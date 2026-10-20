# Préparation ordonnée native — 20 octobre 2026

Le SDK prépare un contrôleur parmi une liste **explicitement autorisée** de
politiques ordinaires, dans l'ordre demandé. Chaque essai utilise le même noyau,
le même support, un seul plafond de pas, ledger et délai absolu. Un succès retient
le contrôleur initial avec son choix et sa prévision compacte ; les contrôleurs
d'essai avancés et les sorties refusées restent privés. Aucun réglage par défaut
n'est changé. [Contrat et exclusions](../../../../docs/movement_preparation.md).

Les ports C++/C/Java partagent cette orchestration. L'ABI 1.134 ajoute cinq entrées
en fin de table, avec 562 exports et 51 configurations contrôlés. Les anciennes
fonctions et permissions restent disponibles. L'extraction du service de capture
est livrée séparément dans `1628505c`, avec ses consommateurs historiques.

## Cinq catégories de validation

1. **Accord physique et propriété.** Prévision et rejeu du contrôleur retourné
   conservent tous leurs points/horloges. Mode source inchangé, contrôleur initial,
   copies partageant leurs charges et export C/Java survivant aux autres owners.
   Les deux ordres de politiques traversent Java, y compris le choix non par défaut.
2. **Causes de refus et interruption.** Collision, quota, invalidité, annulation,
   échéance, source périmée, refus booléen inconnu et exception hôte restent distincts.
   Le refus inconnu empêche un nouvel essai après échec ; aucun quota épuisé ne
   devient une collision. Régression rouge puis verte : annulation avant parcours
   des modes. Les mutations des signaux/échéances du demandeur ne changent pas la
   capture déjà possédée.
3. **Crédits et mémoire.** Le pas d'une commande refusée est débité ; le second
   essai ne reçoit aucun budget neuf. Un refus pendant la croissance du forecast
   détruit son préfixe sans relance. Une route de 16 384 points reste partagée sous
   32 Kio de préparation. Memcheck C++ : 365 allocations/libérations ; C : 414 ;
   zéro octet retenu et zéro erreur dans les deux exécutions, sans suppression.
4. **Ports et anciens consommateurs.** 37 contrats Windows et 37 Linux, incluant
   capture/remplacement, mouvement, modèles pilotés, corps/supports, corpus Ground,
   replans Studio, layouts, exports et frontières. Gradle `check nativeTest build
   verifyPublication` passe sur les deux plateformes ; douze tests du garde de
   parité. Quatre propriétaires sont revus sous les checks Clang 22 configurés,
   avec flags de leur cible ; pas de déclaration de propreté globale.
5. **SDK complet et témoins ordinaires.** Par plateforme, 50 préparations terminent :
   47 choisissent le suivi et trois le freinage. Le contrôleur initial reproduit
   exactement sa prévision ; tous les états, routes, horloges et résultats sont
   comparés aux 100 témoins ordinaires du même SDK/OS. Aucun cas excepté.
   Sous Windows, les trois choix alternatifs dépensent 542/510/695 pas cumulés
   sous le plafond original de 16 384. Les anciens plafonds restent inchangés.

Les huit JSON complets des 100 prévisions ordinaires Linux restent identiques
octet par octet à la référence historique : états physiques, ressources et tous
les autres faits sont conservés. Le profil CPU du SDK complet sur 18 préparations
et leur rejeu conserve également exactement le JSON natif : aucune perte
d'événement/pile inconnue. 53,75 % des échantillons inclusifs passent par la
préparation, 35,16 % par le classificateur de segment. Ces parts se recouvrent ;
installation du monde, témoin de rejeu et sérialisation sont inclus. Ce profil
localise du travail, il ne démontre aucun gain de vitesse et ne mesure pas tous
les consommateurs. La flamme et les piles sont conservées dans l'archive.

Les recettes, entrées, sorties natives et refus sont dans `evidence.tar.gz` ;
`qualification.json` en donne le manifeste. Relecture :

```text
python test/benchmarks/reports/movement-preparation-20261020/verify.py
python tools/test/development.py --scope movement-preparation --build <build-configuré> --publication
```

![Prévisions natives, mêmes axes et plafonds](preparation.png)

Orange pointillé/croix : suivi seul refusé ; bleu/étoile : prévision complète du
contrôleur sélectionné. Positions natives XY recentrées, échelles identiques.
Le rendu ne calcule aucune commande et n'ajoute aucune physique.

## Refus conservés et limites

Le premier comparatif inter-OS échoue sur une différence d'ULP d'un état Windows
ancien comparé à Linux. Le témoin ordinaire Windows reproduit cette différence ;
la campagne finale compare **tous** les acteurs aux références du même OS, sans
exception nominative ni tolérance ajoutée. Le refus initial reste archivé.
Les erreurs de compilation des premiers essais restent conservées également ;
le 37/37 Windows est qualifié séparément de sa première compilation Java refusée,
puis du graphe Gradle final corrigé.

Il s'agit de prévisions **isolées et conditionnelles** après capture des corps
immobiles. Les autres agents actifs sont exclus de ce diagnostic. Ce résultat
ne prouve ni nouvelle arrivée collective, ni physique hôte, ni progrès universel.
Un arrêt demandé par `braking` n'est pas une arrivée. L'autorisation, persistance,
rapport et publication atomique du choix dans le propriétaire Studio restent
à intégrer ; les neuf grands refus locaux Ground restent ouverts. Les anciens
21 benchmarks, la GUI complète, le pic RSS et l'architecture globale ne sont pas
requalifiés par ce scope ; aucun gain CPU global n'est revendiqué.
`remaining` reste à 108/212, PLAN-001/ARCH-001 restent partiels.

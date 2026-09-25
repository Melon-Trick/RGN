# Lecture isolée et routes Studio réservées — ABI 1.99

La capture Engine conserve curseur, supports et action externe en cours. Elle ne
replanifie pas, ne pilote aucun corps réel et ne partage pas ses acquittements avec
l’agent source. Le contrat Java vérifie aussi la survie après destruction de
l’Engine et le refus des acquittements étrangers ou des ticks invalides.

Studio compose les prévisions avec son exécuteur existant, suspend l’horloge
pendant une attente initiale et contrôle tout le déplacement réservé à chaque tick.
Le service cinématique termine le freinage avant de déclarer l’arrivée. Le modèle
physique conserve son propre critère de stationnement.

Validation Windows ARM64 Release, base `79040964` + manifeste archivé :

- 9/9 contrats natifs/ABI/parité et suite Java FFM/check/Spotless/Javadoc/publication,
  dernier cycle ciblé **34,72 s**. Le garde couvre 491 fonctions C et 46 familles.
- 9/9 anciens contrats Engine/réservations et Studio, incluant le corpus Recast,
  après correction de l’arrivée physique. Le premier passage 5/6 est conservé :
  il a détecté une régression réelle, sans assouplissement du test.
- 4/4 trajets échelle/parkour, aller et retour : exécution réservée, capture en
  pleine action et égalité exacte du prochain état prédit/exécuté, arrêt final.
  Les prévisions initialement refusées pour mouvement résiduel sont conservées.
- 3/3 contrats action/ABI dans le profil minimal.
- Deux benchmarks alternés contre `209a4af3`, huit paires et contrôles référence :
  contrats et mesures acceptés, seuils inchangés. Ce diagnostic ciblé ne vaut pas
  campagne globale de performance.
- clang-tidy des unités modifiées : nouvelles erreurs corrigées ; deux diagnostics
  historiques de noms de paramètres des remplacements `new/delete` persistent
  dans le test d’injection d’allocation (déclarations libc++). Aucun masquage ajouté.
- jscpd retrouve les trois clones d’imports Java préexistants ; aucun nouveau clone de méthode. Le seuil zéro reste refusé.
- Images générées depuis les sorties natives puis inspectées.

![Trajets exécutés](catalog.png)

`evidence.tar.xz` conserve manifeste, commandes, rapports et échecs intermédiaires.
Les avertissements Javadoc et les includes manquants ont été corrigés ; les échecs
aux premières invocations avec des noms de cibles incorrects sont conservés aussi.

Limites : réservations Engine composites et reprises collectives Studio avec
actions encore ouvertes ; réception inélastique Studio explicite, aucune simulation
de contact. Les captures refusent les registres d’exécution à effets réels,
retiennent les capacités occupées par les autres actions et ne prédisent pas leur
libération. Stockage des captures détenu par l’appelant, hors quota Engine. Les
révisions de terrain restent contrôlées ; il faut revalider avant publication.
LPA*/D* Lite, flow fields, formations/CBS et GPU restent à intégrer au périmètre
PLAN-001. Aucun ticket n’est clos par ce lot.

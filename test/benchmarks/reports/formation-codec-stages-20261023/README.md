# Étapes du codec de formations — 23 octobre 2026

ARCH-001, référence `6bf2cd0b`. Le codec emprunte le JSON et prépare une seule
valeur privée `FormationProgram`. Guide, repère et places ont leurs helpers
de données ; l'orchestrateur conserve l'ordre de lecture, validation et unique
affectation finale. Les anciens blocs sont retirés du corps central. Aucun
schéma, défaut, type public, mode, ABI1.138 ou algorithme de navigation changé.
Ces helpers synchrones n'acquièrent aucune autorité de mouvement ; charger un
document ne déclenche ni préparation native ni admission de cohorte.

Cinq catégories de validation :

- **Ordre et architecture.**808 tokens conservés après expansion des trois
  phases : encodage, macros d'identités, lecture, validation et publication.
  Le corps initial dépasse le garde cognitif existant à31 ; ce refus est retenu.
  Compilation Clang22, tidy strict et garde cognitif25 passent pour le candidat,
  sans suppression ni relèvement de seuil. Les helpers restent dans le codec
  propriétaire ; aucune façade ou hiérarchie virtuelle supplémentaire.
- **Valeurs et refus.**524 cas par OS, soit512 sous-ensembles des neuf champs
  optionnels et12 entrées invalides. Reçus avant/après identiques par OS :
  819109 octets Windows et818060 Linux, mêmes exceptions typées/messages.
  Aucune identité binaire entre OS revendiquée.
- **Publication et propriété.**Chaque refus conserve la valeur publiée entière,
  les adresses/capacités des vecteurs guide/places et l'entrée JSON. Les succès
  remplacent seulement après validation complète. Memcheck :243602 allocations
  et libérations, zéro erreur/fuite/suppression ; ses524 sorties sont identiques
  au probe natif. Le premier lancement Memcheck visait un temporaire disparu et
  n'a exécuté aucun cas ; le passage retenu reconstruit et analyse dans la même session.
- **Consommateurs.**Neuf contrats avant puis neuf après, par OS : scène, acteurs,
  formations, formation mobile avec tiers et corpus Recast, frontières,
  configuration et baseline numérique. Recettes `development.py`, seuils et
  timeouts originaux conservés. Aucune nouvelle qualification de GUI interactive.
- **Parcours historiques.**137 artefacts par OS sont conservés avant/après :
  135 JSON et deux CSV.62 sont identiques octet par octet ; les autres gardent
  tous leurs faits hors des neuf champs CPU déjà définis par le contrat de
  comparaison natif. Temps simulé, états, arrivées, ressources, géométrie et
  refus restent comparés. Aucun gain CPU/latence annoncé pour cette extraction.

Les deux premiers essais privés Windows liaient encore le main d'un autre test :
ils sont rejetés, jamais comptés comme preuve. Le pilote retenu exige l'objet du
probe et son résumé exact `524,512,12`. Les sources et recettes corrigées sont
conservées ; aucun objet des arbres configurés n'a été remplacé par ce pilote.

`python verify.py --current` vérifie le manifeste et les reçus sans rebuild.
Les contrats natifs/Java validés dans le lot de fitting restent leurs preuves
datées : cette modification de codec Studio n'en relance pas une copie.
Prochaine unité : phases de frame Runner, puis réconciliation finale des écarts.
ARCH-001/PLAN-001 restent ouverts pour leurs obligations plus larges ; les neuf
grands refus Ground et huit optimums exacts CBS ne sont pas déclarés résolus.

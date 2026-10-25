# Domaine des identifiants de régions Ground

Qualification ciblée ARCH-001/LINT-002, 25 octobre 2026, référence `85b6a04a`.
Le [diagnostic rouge](../ground-region-identity-diagnosis-20261025/README.md)
est conservé. Ce lot corrige le succès invalide du producteur watershed et
partage la frontière d'encodage avec monotone/layers. Aucun mode, défaut,
budget, seuil de benchmark ou ABI n'est ajouté ou relevé.

## Cause, correction et architecture

Le bit haut de l'identifiant 16 bits marque une région de bordure ; zéro est
non assigné. Watershed contrôlait seulement `0xffff`. À 32 768 régions sans
bordure peinte, il annonçait un succès avec 9 cellules intérieures portant ce
bit ; à 33 000 régions, 2 097 cellules étaient concernées. Les filtres traitaient
ces identités comme des bordures et `maxRegions` ne décrivait plus les spans.

`isInteriorRegionId` appartient au contrat privé existant
`ground_builder_regions_internal.h`. Les deux affectations du balayage et
l'admission watershed utilisent le même domaine, sans zéro ni bit de bordure.
La borne provient de l'encodage, sans nouveau plafond utilisateur. Les quatre
identités réellement consommées par la peinture d'une bordure sont prises en
compte ; 32 767 régions sans bordure, ou 32 763 avec bordure, restent admises
dans les fixtures natives correspondantes.

Watershed conserve l'ordre de ses étapes : un remplissage échoué peut ne pas
consommer d'identifiant. Le contrôle porte sur une région privée effectivement
formée, avant filtrage, affectation de `maxRegions` ou écriture des spans de
sortie. Un candidat non encodable est abandonné. Le remplissage peut donc avoir
écrit son marqueur dans son scratch privé ; cela ne constitue aucune publication.
La garde historique concurrente `0xffff` et les deux comparaisons de domaine
recopiées chez le producteur de balayage sont remplacées.

Ce prédicat pur coûte **O(1)** temps et mémoire auxiliaire/retenue : ni allocation,
callback, mutation, cache ou transfert de durée de vie. Il corrige un contrat,
sans optimisation algorithmique ni gain CPU global revendiqué. Parcours des
cellules, remplissage, filtres, allocation et libération conservent leurs coûts
existants, exclus de ce compte. La première analyse du header isolé a révélé
sa dépendance transitive au stockage temporaire : l'include propriétaire direct
est maintenant explicite, sans nouvelle suppression Clang.

| Contrat de composition | Propriétaire conservé |
| --- | --- |
| Intent | Configuration Ground publique capturée par la préparation existante. |
| Candidate | Fenêtre compacte et assignations de régions privées du builder ; scratch possédé jusqu'au résultat. |
| Certificate | Domaine d'identité vérifié avant consommation par les filtres ; ce booléen privé ne certifie pas une route corporelle. |
| Admission | Écritures finales des régions puis publication existante provider/Engine après construction réussie ; refus sans ces écritures sur dépassement. |
| ExecutionAuthority | Autorité de mouvement existante inchangée ; le helper ne commande aucun corps. |

Les partitions restent derrière leur contrat existant. Le prédicat de valeur
ne nécessite ni hiérarchie virtuelle ni événement par cellule. La frontière
de construction et ses refus restent chez leurs propriétaires ; aucun bus ou
orchestrateur parallèle n'est ajouté.

## Cinq catégories de validation

1. **Domaine et régression.** La fixture permanente de capacités compactes teste
   36 cas par OS : trois partitions, axes échangés, bordure absente/présente,
   petit témoin, dernière quantité encodable et quantité suivante. Compaction
   et champ de distance sont calculés par les fonctions natives sur des îlots
   de 3×3 cellules ; aucun champ synthétique ne force le chemin watershed.
   Le même test lié au SDK complet de référence échoue sur quatre cas watershed.
   Les six sondes originales sont rejouées : succès représentables identiques,
   puis refus sans `maxRegions` ni assignations de spans publiées.
2. **Contrats et ports.** 36 contrats natifs par OS passent, dont la fixture
   précédente ; Gradle FFM et publication locale passent sur Windows/Linux.
   Les anciens parcours provider/Engine/C/Java et les trois partitions publiques
   sont conservés. Les grandes frontières d'identités sont testées au niveau
   natif privé ; ce lot ne prétend pas les avoir reproduites à travers chaque
   port public, les contours et le maillage final.
3. **Architecture et mémoire.** Quatre unités/header passent Clang 22 avec les
   règles du projet, sans nouvelle suppression. Deux producteurs et la fixture
   permanente sont instrumentés ASan/UBSan/float-cast ; le reste du SDK ne l'est
   pas. Cinq clients privés liés au SDK complet correspondant passent Memcheck :
   32 889 allocations et libérations, 72 595 911 octets cumulés, zéro erreur et
   zéro octet vivant à la sortie. Les 193 headers publics, trois entrées de
   configuration, ABI 1.139 et baseline numérique 164 restent inchangés.
4. **Consommateurs historiques.** Les 208 paires JSON et 24 paires CSV Recast
   concordent sur trois mondes édités et les deux directions. Seuls quatre
   timers nommés et les identités sous bijection vérifiée sont normalisés ; le
   CSV omet seulement `query_ms`. Les 29 routes sérialisées sont identiques
   octet par octet. Studio Windows est relié et ses six contrats consommateurs
   passent ; aucune session GUI interactive n'est qualifiée.
5. **Non-régression.** Seuls les deux producteurs de régions diffèrent sur les
   427 membres SDK par OS ; les 425 autres sont identiques. Les 21 contrats
   absolus de benchmark passent pour les deux rôles : 18 clients identiques et
   trois comparaisons temporelles passant leur politique inchangée. Les 24
   petits objets clients ont été compilés une seule fois, partagés entre les
   deux liens SDK ; aucune copie complète de SDK par tentative. La boucle
   streaming de 32 requêtes mesure 172,603→168,365 ms, contrôle 174,686 ms,
   toutes observations vérifiées sous 320 ms. Aucun gain causal global déduit.

![Comparaison des sorties natives](region-domain.png)

Succès 1, refus 0 ; les sondes illustrées ne peignent aucune bordure, donc leur
nombre attendu de cellules marquées bordure vaut zéro. Les temps des sondes
de diagnostic ne sont pas des benchmarks contrôlés.

## Preuves et limites

Le [manifest](manifest.json) conserve 829 fichiers, 265 052 416 octets décodés,
dans une [archive de 1 108 239 octets](evidence.zip). Chaque membre est relu et
comparé avant publication par le propriétaire d'archivage existant. Sources,
commandes, résultats JUnit, diagnostics initiaux, logs mémoire, captures et
mesures sont conservés ; SDK, exécutables et objets restent hors de l'archive.
Une seule référence statique par OS et les arbres configurés sont réutilisés.
Les trois copies brutes devenues redondantes sont retirées après comparaison
avec cette archive : 278 462 943 octets Windows logiques et 147 537 993 octets
Linux logiques. [Reçu Windows](retirement-windows.json), [reçu Linux](retirement-linux.json).
Ces octets Linux ne sont pas ajoutés à l'espace libre Windows ni présentés
comme une contraction du VHD WSL. SDK et références nécessaires sont conservés.

```text
python test/benchmarks/reports/ground-region-identity-20261025/verify.py
python test/benchmarks/reports/ground-region-identity-20261025/verify.py --check-source
```

Le second mode contrôle aussi les sources courantes. Les vérifications couvrent
le contrat natif d'identité et les consommateurs listés ; elles ne prouvent pas
toutes les géométries, la mémoire globale, la physique, macOS ou toute l'interface
Studio. Les autres conversions, portées statiques et neuf grands refus Ground
restent ouverts. Aucune case globale close : **120 validés / 102 ouverts**.

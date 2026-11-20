# Objectif RGN

## Tâche courante — Contrat de mission et Robot en Java

U25 et U33. Le [Robot et le DSL C++](docs/architecture.md#mission-robot)
sont le contrat de référence. Cette tranche projette les conditions,
décisions, états, faits, événements, minuteries, montages, actions et
Robot dans les bindings Java. Elle qualifie l'inspection et le rejeu
bornés d'une même mission, y compris ses preuves de mouvement.

### Contrat et choix à vérifier

- Utiliser les propriétaires JNI et les formes de valeurs déjà employés
  par la bibliothèque. Les builders Java capturent des constructions
  typées et les transmettent aux propriétaires C++. Les décisions,
  ressources et effets relèvent du noyau. Comparer la déclaration
  compacte par lot et des appels fins, en préservant les diagnostics,
  les plafonds et les identités fortes. Garder le transport propre
  à chaque famille de fonctions.
- Préserver tous les porteurs d'identités, types de valeurs, états de
  refus et reçus. Couvrir les conditions AND, OR, NOT et XOR, ainsi
  que IF, THEN, ELSE IF, ELSE et l'indéterminé. Exposer le graphe,
  l'historique, les minuteries, les ports et les actions avec leurs
  confirmations et leur reprise. Reprendre le profil, le contexte,
  les observations et les preuves de mouvement déjà projetés.
- Une mission ou un Robot Java possède son handle natif et respecte
  la réentrance, le thread et les durées de vie du noyau. Les tableaux,
  chaînes et vues de callbacks empruntent le contexte d'appel. Les
  ressources capturées utilisent les propriétaires existants. Les
  références Java retenues ont une destruction explicite. Vérifier
  l'effet d'un reçu terminal avant de retirer le propriétaire physique.
- Inspecter les états, ordres, reçus et refus avec leur provenance.
  Le rejeu doit séparer la lecture des faits enregistrés de
  l'application réelle des commandes. Borner les traces et le travail
  par des limites explicites. Comparer le même scénario dans les
  deux langages et retrouver les résultats après un refus puis
  une reprise. Les traces restent opt-in.

[JNI, références locales, globales et exceptions](https://docs.oracle.com/en/java/javase/25/docs/specs/jni/design.html) ·
[Android NDK, appels JNI et durées de vie](https://developer.android.com/ndk/guides/jni-tips) ·
[ROS 2 IDL, mappage typé et limites](https://design.ros2.org/articles/idl_interface_definition.html) ·
[W3C SCXML, traitement des entrées](https://www.w3.org/TR/scxml/#AlgorithmforSCXMLInterpretation).

### Validation et prochaine action

Inventorier les propriétaires Java et les délais de vie de leurs
captures en commençant par les valeurs et les conditions de mission.
Projeter chaque famille et construire les tests ciblés sur Windows et
Linux x64 avec `-Xcheck:jni`. Couvrir les schémas et décisions,
la hiérarchie, les actions et reçus, le Robot sous autorité réelle,
puis l'inspection, le rejeu et les quotas. Qualifier le JAR et ses
ressources natives et remplacer le JAR Maven local en version 1.0.0
selon les instructions de publication existantes.

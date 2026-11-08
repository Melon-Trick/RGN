# Objectif RGN

Conduire la refonte du [cahier des charges](cahier_des_charges.md), selon
[l'organisation](docs/architecture.md) et les [contrats de navigation](docs/navigation.md),
avec un noyau unifié et des tranches qualifiées. [Backlog global](remaining.md).
L'objectif Codex demeure actif jusqu'à sa réalisation complète.

## Tâche courante — T119 — Exposer les préférences de steering composables en C et Java

### Contexte et exigences

Le builder natif sait évaluer des termes pondérés et
[composer plusieurs axes](docs/kernel.md#steering-multi-axis). Ces
préférences sont indépendantes du choix de trajectoire et de l'autorité
d'exécution. Les bindings n'ont pas encore d'entrée équivalente.
Cette tranche met à disposition une première composition exploitable par
les hôtes C et Java pour U04, U05, U06, U07 et U19.

### P01 — Partager le calcul et préserver la distinction entre préférence et mouvement

Raccorder les termes pondérés, les cibles cinématiques et la composition
distance, tangente et cap au registre et au builder natifs. Le résultat
porte le statut, les vecteurs présents, l'époque, la provenance de
configuration et les diagnostics de ressources. L'observation et la
prédiction éventuelle restent des entrées hôtes. Conserver le sens des
poids nuls, des limites et de la fraîcheur des observations.

Un algorithme Java créerait un second calcul et des résultats divergents.
Présenter un vecteur comme une commande donnerait à l'hôte une garantie
physique que le calcul de préférence ne fournit pas. La validation de
trajectoire, l'admission et le contrôle de déplacement restent dans leurs
propriétaires. Le raccord des autres axes et des extensions de registre
sera vérifié séparément.
[Reynolds, composition et séparation des niveaux](https://www.red3d.com/cwr/papers/1999/gdc99steer.html) ·
[van den Berg et al., préférence et contraintes de vitesse](https://gamma-web.iacs.umd.edu/ORCA/) ·
[OpenJDK, génération et durées de vie FFM](https://github.com/openjdk/jextract/blob/master/doc/GUIDE.md).

### P02 — Borner le transport et garder les clés du registre

Ajouter des entrées C typées, des clés de stratégie bornées et des
enregistrements Java construits par le binding généré. Les paramètres,
présences et plafonds sont explicites. Les tableaux et observations
sont empruntés pendant l'appel. Borner et comptabiliser leur conversion
avant allocation. Renvoyer les refus de stratégie, d'observation ou de
ressources sans préférence partielle.

Un catalogue fermé de stratégies dans l'ABI imposerait de renuméroter
ou de faire évoluer deux catalogues à chaque ajout. Un format texte
générique déplacerait validation et coûts vers un parseur. Le contrat
typé peut évoluer par ajouts. La vue publique doit préciser les axes et
les variantes exposés. Voir les trois sources de P01.

### P03 — Séparer les durées de vie et les mesures

Le registre de stratégies intégrées est initialisé une fois par thread
natif. Il ne conserve aucun état agent ni aucun pointeur hôte. Un même
appel utilise le builder et la configuration versionnée existants,
avec les quotas des services de recherche et d'exécution désactivés.
Chaque tranche de conversion du tableau est précontrôlée avant
allocation, et les octets des clés empruntées sont débités du même
grant que le calcul. La composition de trois axes convertit dans des
records locaux de taille constante.

Java encode les clés UTF-8 directement dans une arena par appel.
Séparer les compteurs de l'arena Java, de la conversion C++ et du
scratch natif rend leurs plafonds vérifiables. Ces compteurs ne
couvrent ni les objets du demandeur ni le coût fixe du registre.
Un registre reconstruit à chaque appel multiplierait les allocations.
Un singleton partagé imposerait un verrou autour d'un propriétaire
non réentrant. Les champs d'observation non exposés et les extensions
du registre restent à raccorder. Voir les trois sources de P01.

### Critères de fin

1. Évaluer en C et Java des termes pondérés avec paramètres explicites,
   avec les mêmes résultats et diagnostics que le calcul natif.
2. Composer distance, tangente et cap à partir des observations de
   l'hôte, y compris une observation cinématique et une orientation.
3. Vérifier clés inconnues, champs incompatibles, époque périmée et
   épuisement du budget de calcul ou de conversion.
4. Vérifier les bancs directs sur Windows et Linux et le paquet Java
   applicable. Documenter les limites du binding et les durées de vie.

### Prochaine action

Les contrats directs et les régressions natives passent sur Windows
et Linux. Le paquet Windows passe. Publier le lot et remplacer ce
bloc. [Bilan de réalisation](docs/build.md#java-steering-preferences).

# Résultats complets des callbacks hôtes

L'ABI 1.43 ajoute `bts_navigation_path_write_result(path, request)`. Les callbacks
providers et planners utilisent le même writer natif. Le transfert copie le
`Path` existant entier et partage ses captures immuables de topologie : points
et métadonnées, échantillons de corridor, révisions de volumes/repères,
transformations, portails et payloads, discontinuités, statistiques de recherche,
de hiérarchie et de post-traitement. La longueur géométrique est recalculée.

En Java, retourner le résultat exact de `request.complete` :

```java
try (var provider = sdk.provider(p -> p.domain(domain).bounds(bounds)
        .strategy(request -> {
            try (var source = volume.findPath(request.query())) {
                return request.complete(source, ProviderStatus.SUCCESS);
            }
        }))) {
    // Le trajet retourné conserve sa topologie après fermeture de source.
}
```

Le statut SUCCESS ou PARTIAL reste explicite et doit correspondre au résultat
d'origine. La source peut être fermée immédiatement après le transfert. Java
refuse les ressources d'un autre SDK, les appels hors du thread/durée du callback
et un autre résultat retourné après le transfert. L'ancien résultat de points
reste disponible pour les algorithmes qui ne produisent que ces données.

Un transfert est exclusif : le répéter, fournir une source nulle ou utiliser
ensuite l'ancien writer de points/statistiques invalide toute la requête, même
si le callback ignore le refus. L'allocation échoue sans publier un préfixe.
Un planner Volume exige la présence de l'identité et de la révision de son
snapshot dans le trajet transféré ; il ne réétiquette pas un ancien trajet.

## Portée

Le moteur conserve exactement un résultat natif préexistant. Ce n'est pas un
constructeur C/Java arbitraire de topologie et de provenance. La composition
manuelle de tous les champs et leurs lecteurs publics restent à compléter.
Un `Path` ne contient pas d'oracle physique : les contraintes et propriétaires
physiques relèvent des plans et de l'orchestration. Transférer le chemin ne le
certifie pas contre un autre monde, un autre corps ou une nouvelle politique.

Aucun layout historique de requête/plugin ne change. Une seule entrée s'ajoute
en fin de table (178 fonctions, 1 456 octets sur 64 bits) ; Java requiert 1.43.
Les anciens préfixes restent testés. Les callbacks C doivent respecter les mêmes
conditions de durée de vie et provenir de la même instance native.

[Validation et preuves](../test/benchmarks/reports/path-transfer-20260917/README.md).

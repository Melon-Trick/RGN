# Événements runtime

`NavigationEventStream` est le buffer commun C++/C/Java. Le scheduler et les
registres publient directement dans ce même propriétaire natif. La capacité
est configurable ; les événements les plus anciens sont évincés lorsqu'il est
plein. `stats()` expose occupation, publications et pertes. `drain(maximum)`
retire un lot ordonné par séquence et renvoie des valeurs Java indépendantes.

```java
try (var events = sdk.events(4096);
     var scheduler = sdk.createScheduler(new SchedulerConfig(2, 128), events);
     var registry = sdk.planners().registry(events)) {
    // Soumettre les requêtes, puis lire events.drain(256) et events.stats().
}
```

Les payloads sont typés : requête (phase et résultat), chunk (phase et nombre de
volumes), registre (famille, phase et handle générationnel). Les timestamps sont
ceux de l'horloge monotone native, sans correspondance avec une date civile. La
séquence exprime l'ordre de publication ; les threads producteurs peuvent
publier leurs phases concurremment. Attendre un résultat ne remplace pas la
synchronisation du producteur si l'on veut drainer sa dernière notification.

Fermer le handle de lecture ne détruit pas le flux encore retenu par un producteur.
Un handle d'une autre instance SDK est refusé. Les gardes d'emprunt Java sont
partagées par tous les `NativeResource`. Ce port vise les producteurs runtime
existants : la façade `NavigationEngine` n'a pas de contrat C++ d'event sink à
imiter. Le producteur de streaming Volume utilisera le même flux dans son port.

ABI 1.46 : cinq fonctions terminales, 188 fonctions et table de 1 536 octets.
Le suffixe optionnel de création scheduler porte sa taille à 32 octets ; les
anciens préfixes de 24 octets restent acceptés.
[Preuves](../test/benchmarks/reports/runtime-events-20260917/README.md).

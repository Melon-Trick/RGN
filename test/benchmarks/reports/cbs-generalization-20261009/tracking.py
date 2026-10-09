import json
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
REPORT = ROOT / 'test/benchmarks/reports/cbs-generalization-20261009'
assert json.loads((REPORT / 'receipt.json').read_text(encoding='utf-8'))['new_guard_scope_passed']
old_start = 'CBS physique actuel (9 octobre, ABI1.124) :'
old_end = 'GPU et autres plateformes restent non qualifiés.'
summary = (
    'CBS physique actuel (9 octobre, ABI1.124) : exact et boundedArrival seuls ; '
    'EES retiré, identité2 et clé persistée refusées sans fallback. '
    'Robustesse qualifiée :160 admissions de cache/12 reprises après refus, GCC strict '
    'et ASan/UBSan ;quatre terrains supplémentaires,24 scènes/72 arrivées et quatre '
    'refus de formation prouvés géométriquement avant CBS. Douze comparaisons exact/borné '
    'restent sous1,25 (maximum observé1,01942). CBS/Recast22, complément7, nouveaux gardes '
    'Studio8 passent ;ancien scope de cartes1/2 (Volume timeout240,04s), puis '
    'Volume seul de nouveau au timeout240,02s. Dernier trajet isolé au délai120 '
    'passe :douze cartes historiques/36 arrivées et120 champs de catalogue exacts, '
    'mais garde temporelle toujours refusée. Bibliothèque native, DLL et runner identiques au retrait EES ;les preuves '
    'C/Java, corpus3456 et dix grands bornés sont conservées par identité, sans nouveau '
    'rejeu de ces grands cas. [Quatre catégories et limites]('
    'test/benchmarks/reports/cbs-generalization-20261009/README.md). '
    'Prochaine action :attribuer le délai du groupe Volume (construction/requêtes/exécution), '
    'puis les misses et recalculs de minima/raffinement sous exact/borné avant tout '
    'changement de politique ;les admissions ne montrent ni '
    'croissance à chaud ni fuite. Huit grands exacts historiquement refusés restent '
    'ouverts. Aucun ticket clos ;progrès universel, CPU, mémoire totale, capacités '
    'hôtes, GPU et autres plateformes restent non qualifiés.')
for name in ('tickets.md', 'remaining.md', 'debt.md', 'strat.md', 'docs/HANDOFF.md'):
    path = ROOT / name
    text = path.read_text(encoding='utf-8')
    assert text.count(old_start) == 1, name
    begin = text.index(old_start)
    end = text.index(old_end, begin) + len(old_end)
    replacement = summary.replace('(test/', '(../test/') if name.startswith('docs/') else summary
    text = text[:begin] + replacement + text[end:]
    if name == 'remaining.md':
        anchor = '- [x] Retirer EES et ses surfaces C++/C/Java/Studio ;'
        position = text.index(anchor)
        text = text[:position] + (
            '- [x] Qualifier les admissions/reprises des deux caches de minima et les '
            'formations sur quatre terrains supplémentaires :160 admissions/12 reprises, '
            '24 scènes arrivées et quatre refus géométriques avant CBS ;ancien corpus de '
            'douze cartes rejoué, seuils inchangés. '
            '[Quatre catégories](test/benchmarks/reports/cbs-generalization-20261009/README.md).\n'
        ) + text[position:]
    if name == 'docs/HANDOFF.md':
        header = 'CBS actuel :exact et borné uniquement (ABI1.124) ;EES retiré, anciennes identités refusées sans fallback. Borné1,25 dix grands arrivés après retrait, métriques exactement conservées ;exact large reste ouvert.'
        assert header in text
        text = text.replace(header, 'CBS actuel :exact et borné uniquement (ABI1.124) ;EES retiré. '
                            'Quatre terrains supplémentaires :24 scènes arrivées, quatre formations '
                            'inaccessibles refusées avant CBS ;gardes22/7/8 et caches160/12 passent. '
                            'Ancien Volume deux timeouts240 ;dernier trajet seul passe à120. '
                            'Huit grands exacts historiquement au quota restent ouverts.')
        text = text.replace('[Périmètre courant](../test/benchmarks/reports/cbs-ees-removal-20261009/README.md).',
                            '[Périmètre courant](../test/benchmarks/reports/cbs-generalization-20261009/README.md).', 1)
    path.write_text(text, encoding='utf-8')

path = ROOT / 'docs/frameworks.md'
text = path.read_text(encoding='utf-8')
line = next(line for line in text.splitlines() if line.startswith('| Identités privées des slots CBS |'))
replacement = line[:-2] + (' ;160 admissions et12 reprises après refus sur deux layouts, '
                          'capacité figée/annulation/PMR qualifiés GCC13 et Clang22 ASan/UBSan. '
                          '[Gardes de robustesse](../test/benchmarks/reports/cbs-generalization-20261009/README.md) |')
text = text.replace(line, replacement, 1)
text = text.replace('Familles publiques exact/boundedArrival (ABI1.123)',
                    'Familles publiques exact/boundedArrival (ABI1.124)')
path.write_text(text, encoding='utf-8')

path = ROOT / 'docs/architecture_review_findings.md'
text = path.read_text(encoding='utf-8')
line = next(line for line in text.splitlines() if line.startswith('| A10 / PLAN-001 |'))
status = (
    'Exact/borné restent composés sous contrats, ABI1.124 ;EES et ses ports exclusifs retirés '
    '([retrait](../test/benchmarks/reports/cbs-ees-removal-20261009/README.md)). '
    'Lot de robustesse sans source algorithmique modifiée :admissions/reprises des slots '
    'sous contrat existant,160 cas/12 reprises et sanitaires ;exécution native partagée '
    'par les replays positifs/négatifs, oracle géométrique de test séparé, aucun dispatch '
    'par carte dans la production. Quatre terrains supplémentaires qualifient24 scènes '
    'arrivées et quatre refus pré-CBS ;CBS/Recast22, complément7 et Studio8. '
    'Ancien scope historique1/2 (Volume timeout240,04s), Volume seul de nouveau '
    'refusé à240,02s ;dernier trajet seul passe au délai120. Garde temporelle '
    'toujours refusée, métriques physiques des douze scènes conservées. '
    'Archive/DLL/runner identiques, aucune nouvelle identité publique ni code Java. '
    '[Quatre catégories](../test/benchmarks/reports/cbs-generalization-20261009/README.md). '
    'Les consultations déplacées peuvent transformer des hits en misses '
    '([effets](../test/benchmarks/reports/cbs-cache-effects-20261009/README.md)) ;pruning '
    'rejeté pour28 hausses individuelles '
    '([contre-exemples](../test/benchmarks/reports/cbs-dominated-selection-rejected-20261009/README.md)). '
    'Composition/dépendances et transport Java gardent leurs preuves datées '
    '([fondation](../test/benchmarks/reports/cbs-clean-foundation-20261009/README.md), '
    '[composition](../test/benchmarks/reports/cbs-domain-composition-20261009/README.md), '
    '[Java](../test/benchmarks/reports/java-cbs-transport-20261009/README.md)). '
    'Minima/raffinement et huit grands exacts au quota restent à caractériser ;aucune '
    'qualification globale, mémoire processus ou GUI interactive.')
replacement = ' | '.join(line.split(' | ')[:-1]) + ' | ' + status + ' |'
text = text.replace(line, replacement, 1)
path.write_text(text, encoding='utf-8')

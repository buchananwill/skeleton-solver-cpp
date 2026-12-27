// The geometry data's digest, gather, proof and reader, each refusal fired on a plant (oracle decision 42).
// Run: node tools/oracle/oracle_geometry.test.mjs [upstream-root]
import assert from 'node:assert/strict';
import {readFileSync, rmSync} from 'node:fs';
import {join} from 'node:path';
import {before, describe, it} from 'node:test';
import {caseId, writeUnder} from './corpus.mjs';
import {GEOMETRY_DIRECTORY} from './data_sets.mjs';
import {doubleHex, nextUp} from './double_bits.mjs';
import {REQUIRED_BRANCHES, findBranchGaps} from './geometry_branches.mjs';
import {gatherGeometryCases, isUnswept, isUnsweptFile} from './geometry_corpus.mjs';
import {fnv1a64} from './geometry_digest.mjs';
import {formatGeometryCase, geometryFile, writeGeometry} from './geometry_format.mjs';
import {gatherGeometryOf, recordGeometryCases} from './geometry_gather.mjs';
import {directionKey, observeFallbackWalks, recordingMath} from './geometry_observation.mjs';
import {planOf} from './geometry_plan.mjs';
import {countFailures, proveGeometryData, proveGeometryFiles} from './geometry_proof.mjs';
import {parseGeometryCase, parseGeometryIndex} from './geometry_read.mjs';
import {recordGeometryCase} from './geometry_record.mjs';
import {directionSites} from './geometry_sites.mjs';
import {ENVELOPE_CUTS, ROOT, emptyDirectory, plantsOn, refusesEachCut} from './oracle_test_support.mjs';
import {UPSTREAM_COMMIT} from './pins.mjs';
import {NO_GOLDENS, compareTrees} from './proof.mjs';
import {readPinnedSources} from './upstream_checkout.mjs';
import {loadUpstream} from './upstream_modules.mjs';

/** FNV-1a of 64 bits in `BigInt`, apart from the exporter's two-halves form. */
function independentDigest(lines) {
    let hash = 0xcbf29ce484222325n;
    for (const byte of Buffer.from(lines.map(line => `${line}\n`).join(''), 'ascii')) {
        hash = BigInt.asUintN(64, (hash ^ BigInt(byte)) * 0x100000001b3n);
    }
    return hash.toString(16).padStart(16, '0');
}

/** A number as a values line spells it, as the 16 digits of its bits, any NaN as one. */
function bitsOfSpelling(spelling) {
    if (spelling === '-') return spelling;
    if (spelling === 'nan') return '7ff8000000000000';
    const bytes = Buffer.alloc(8);
    bytes.writeDoubleBE(Number(spelling.replace('inf', 'Infinity')));
    return bytes.toString('hex');
}

/** Where the numbers lie among the words of each kind of values line. */
const NUMBER_PLACES = {
    node_offsets: words => i => i >= 2,
    ring: () => () => false,
    ring_vertex: () => i => i === 3 || i === 4,
    chain: words => i => i >= words.length - 4,
    cycle: () => () => false,
    strip: words => i => i > 3 + Number(words[2]),
    strip_boundary: () => i => i >= 3,
    strip_hole: () => i => i >= 4,
    strip_frontage: () => i => i >= 3,
};

/** A values line as a digest takes it. */
function digestedLine(line) {
    const words = line.split(' ');
    const isNumber = NUMBER_PLACES[words[0]](words);
    return words.map((word, i) => isNumber(i) ? bitsOfSpelling(word) : word).join(' ');
}

/** The lines of the values file's `header` query that its digest is of. */
function digestedBody(text, header) {
    const lines = text.split('\n');
    const start = lines.indexOf(header) + 1;
    assert.ok(start > 0, `no query ${header}`);
    const length = lines.slice(start).findIndex(line => /^(projection|strips|end)\b/.test(line));
    return lines.slice(start, start + length).filter(line => !/^(street_calls|corner) /.test(line)).map(digestedLine);
}

describe('the digest', () => {
    it('is FNV-1a of 64 bits, as published', () => {
        assert.equal(fnv1a64(''), 'cbf29ce484222325');
        assert.equal(fnv1a64('a'), 'af63dc4c8601ec8c');
        assert.equal(fnv1a64('foobar'), '85944171f73967e8');
    });

    it('refuses text that is not ASCII, and spells a double as its bits and any NaN as one', () => {
        assert.throws(() => fnv1a64('\u2032'), /ASCII/);
        assert.equal(doubleHex(1), '3ff0000000000000');
        assert.equal(doubleHex(-0), '8000000000000000');
        assert.equal(doubleHex(NaN), '7ff8000000000000');
        assert.equal(doubleHex(-Infinity), 'fff0000000000000');
        assert.notEqual(doubleHex(0), doubleHex(-0));
    });
});

describe('the recording of what upstream passes Math.atan2', () => {
    it('keeps each distinct pair once, by its bits, in the order first given, and gives the runtime its answer', () => {
        const {math, directions} = recordingMath();
        assert.equal(math.atan2(1, 2), Math.atan2(1, 2));
        math.atan2(1, 2);
        math.atan2(-0, 0);
        math.atan2(0, 0);
        assert.deepEqual(directions(), [{x: 2, y: 1}, {x: 0, y: -0}, {x: 0, y: 0}]);
        assert.ok(Object.is(directions()[1].y, -0));
    });
});

/** The cases the plants are made on: those of no sweep suite, and one sweep cell. */
const PLANT_SWEEP_CELL = 'corpus_0_000001_awkward_heptagon';
const isPlantCase = item => isUnswept(item) || (item.suite === 'sweep_corpus' && item.name === PLANT_SWEEP_CELL);

describe('the geometry data', () => {
    let upstream;
    let cases;
    let gathered;
    let written;
    let hostile;

    before(() => {
        upstream = loadUpstream(ROOT, readPinnedSources(ROOT, UPSTREAM_COMMIT));
        cases = gatherGeometryCases(upstream, isPlantCase);
        gathered = gatherGeometryOf(upstream, cases);
        hostile = cases.find(held => held.hostile);
        written = emptyDirectory('geometry');
        writeGeometry(gathered, join(written, GEOMETRY_DIRECTORY));
    });

    const {planted, failuresOf, plantedFile} =
        plantsOn(() => written, GEOMETRY_DIRECTORY, copy => proveGeometryFiles(gathered, copy));
    const recordOf = kind => gathered.records.find(record => record.kind === kind);
    const textOf = path => readFileSync(join(written, GEOMETRY_DIRECTORY, path), 'utf8');
    const pathOfKind = kind => geometryFile(recordOf(kind).item);
    const hostilePath = () => geometryFile(hostile.item);
    const withCore = change => ({...upstream.core, ...change});

    it('proves the unplanted files, and the data but for what only the whole of it can count', () => {
        assert.deepEqual(failuresOf(written), []);
        const whole = proveGeometryData(gathered, written);
        assert.ok(whole.length > 0 && whole.every(failure => failure.startsWith('geometry data: ')));
    });

    it('reaches every branch that decision 6 requires within the roster and the exhibits', () => {
        assert.deepEqual(findBranchGaps(gathered.records), []);
    });

    it('asks each kind of case what decision 3 says', () => {
        const forms = new Map(gathered.records.map(({kind, form}) => [kind, form]));
        assert.deepEqual(Object.fromEntries(forms),
            {roster: 'values', incomplete: 'values', sweep: 'digest', exhibit: 'values'});
        const asked = planOf(upstream.core, hostile);
        const depths = asked.strips.map(({depth}) => depth);
        assert.ok(depths.some(depth => Object.is(depth, -0)));
        assert.ok(depths.some(Number.isNaN));
        assert.ok(asked.strips.some(({options}) => options.argument === nextUp(Math.PI)));
        assert.equal(asked.strips.filter(({options}) => options.policy === 'mitre').length, 3 + 4);
        assert.equal(planOf(upstream.core, cases.find(({kind}) => kind === 'incomplete')).strips.length, 1);
    });

    it('records the exhibits of both notes, the second at each of its four scales', () => {
        const exhibits = gathered.records.filter(({kind}) => kind === 'exhibit').map(({item}) => item.name);
        assert.deepEqual(exhibits, ['offset_rings_lost_beside_event', 'consumer_bars_1', 'consumer_bars_1e_9',
            'consumer_bars_1e_10', 'consumer_bars_1e_11']);
        const lost = textOf(geometryFile({suite: 'exhibits', name: exhibits[0]}));
        assert.match(lost, /^projection 0\.9999999999999997\n(ring|chain)/m);
        assert.match(lost, /^chain 0 no_successor /m);
    });

    it('draws the sites of direction_angle from upstream: its walls, each as upstream takes its angle', () => {
        const sites = directionSites(upstream);
        assert.ok(sites.length > 1000);
        const keys = sites.map(directionKey);
        assert.equal(new Set(keys).size, keys.length);
        const {nodes, edges} = hostile.result.graph;
        const {source, target} = edges[0];
        const wall = {x: nodes[target].position.x - nodes[source].position.x,
            y: nodes[target].position.y - nodes[source].position.y};
        assert.ok(keys.includes(directionKey(wall)));
    });

    describe('the proof', () => {
        it('fails on a changed value, a flipped zero, a changed digest and a changed exhibit graph', () => {
            const changed = plantedFile(hostilePath(),
                text => text.replace(/^(?<head>ring_vertex 0 1 \S+ )\S+/m, '$<head>999'));
            assert.ok(changed.includes(`geometry/${hostilePath()}: differs from the live gather`));
            const flipped = plantedFile(hostilePath(),
                text => text.replace(/^(?<head>ring_vertex 0 0 )0 /m, '$<head>-0 '));
            assert.ok(flipped.includes(`geometry/${hostilePath()}: differs from the live gather`));
            const sweep = pathOfKind('sweep');
            // The last digit is made another than it was.
            const digest = plantedFile(sweep, text => text.replace(/^(?<head>digest [0-9a-f]{15})(?<last>[0-9a-f])$/m,
                (_line, head, last) => `${head}${last === '0' ? '1' : '0'}`));
            assert.ok(digest.includes(`geometry/${sweep}: differs from the live gather`));
            const exhibit = geometryFile(recordOf('exhibit').item, 'case');
            const graph = plantedFile(exhibit, text => text.replace(/^vertex 0 0 .*$/m, 'vertex 0 0 7 7'));
            assert.ok(graph.includes(`geometry/${exhibit}: differs from the live gather`));
        });

        it('fails on a missing file, a surplus file and a changed index', () => {
            const missing = failuresOf(planted(directory =>
                rmSync(join(directory, GEOMETRY_DIRECTORY, hostilePath()))));
            assert.ok(missing.includes(`missing: geometry/${hostilePath()}`));
            const surplus = failuresOf(planted(directory =>
                writeUnder(directory, `${GEOMETRY_DIRECTORY}/single/planted.geometry`, 'planted\n')));
            assert.ok(surplus.includes('surplus: geometry/single/planted.geometry'));
            const indexed = plantedFile('index.txt',
                text => text.replace(/^fractions 6 0 /m, 'fractions 6 -0 '));
            assert.ok(indexed.some(failure => failure.startsWith('geometry/index.txt: ')));
        });

        it('compares the unswept files alone for the run that writes no sweep cell', () => {
            const sweepFile = `${GEOMETRY_DIRECTORY}/${pathOfKind('sweep')}`;
            const compared = path => compareTrees(join(written, GEOMETRY_DIRECTORY),
                join(planted(directory => rmSync(join(directory, path))), GEOMETRY_DIRECTORY),
                {goldens: NO_GOLDENS, isCompared: isUnsweptFile}).failures;
            assert.deepEqual(compared(sweepFile), []);
            assert.deepEqual(compared(`${GEOMETRY_DIRECTORY}/${hostilePath()}`), [`missing: ${hostilePath()}`]);
        });

        it("fails where a kind's count or a suite's is not decision 3's", () => {
            const rows = (kind, suite, count) => Array.from({length: count}, () => ({kind, item: {suite}}));
            const whole = [
                ...rows('roster', 'single', 59), ...rows('roster', 'weighted', 10), ...rows('roster', 'holed', 21),
                ...rows('sweep', 'sweep_corpus', 941), ...rows('incomplete', 'single', 38),
                ...rows('exhibit', 'exhibits', 5),
            ];
            assert.deepEqual(countFailures(whole), []);
            assert.deepEqual(countFailures(whole.slice(1)), [
                'geometry data: 89 roster cases, not 90', 'geometry data: 58 complete cases of single, not 59',
            ]);
        });

        it('fails where a branch that decision 6 requires has no query, and not where a branch may have none', () => {
            const reaching = Object.fromEntries(Object.keys(REQUIRED_BRANCHES).map(name => [name, 1]));
            assert.deepEqual(findBranchGaps([{branches: reaching}]), []);
            for (const [name, label] of Object.entries(REQUIRED_BRANCHES)) {
                assert.deepEqual(findBranchGaps([{branches: {...reaching, [name]: 0}}]), [`no query reaches ${label}`]);
            }
            assert.deepEqual(findBranchGaps([{branches: {...reaching, rejoinedChains: 0}}]), []);
            const without = ({
                ...gathered,
                records: gathered.records.map(record => ({...record, branches: {...record.branches, mergedRuns: 0}})),
            });
            assert.ok(proveGeometryData(without, written).includes('geometry data: no query reaches merged runs'));
        });
    });

    it('digests the lines that the values form of the same answers writes', () => {
        const cell = cases.find(({kind}) => kind === 'sweep');
        const digested = recordGeometryCase(upstream.core, cell);
        // The roster's queries hold every query of a sweep cell, in values.
        const values = recordGeometryCase(upstream.core, {...cell, kind: 'roster'});
        const text = formatGeometryCase(values);
        const lines = formatGeometryCase(digested).split('\n');
        assert.equal(digested.nodeOffsets.digest,
            independentDigest([digestedLine(text.split('\n').find(line => line.startsWith('node_offsets ')))]),
            caseId(cell.item));
        const headers = lines.filter(line => /^(projection|strips) /.test(line));
        assert.equal(headers.length, 7);
        for (const header of headers) {
            const digest = lines[lines.indexOf(header) + 1];
            assert.equal(digest, `digest ${independentDigest(digestedBody(text, header))}`, header);
        }
    });

    describe('the recording', () => {
        const refuses = (core, pattern, geometryCase = hostile) =>
            assert.throws(() => recordGeometryCase(core, geometryCase), pattern);

        it('fails where a refusal is not the one its arguments earn', () => {
            refuses(withCore({computeStrips: (result, options) =>
                Number.isNaN(options.depth) ? [] : upstream.core.computeStrips(result, options)}),
            /the strips at NaN: refused as null, where its arguments earn invalid_offset/);
            let asks = 0;
            refuses(withCore({computeMaxOffset: result => {
                // The plan's own ask is answered; the recording's is refused.
                if (asks++ === 0) return upstream.core.computeMaxOffset(result);
                throw new Error('computeMaxOffset requires a complete skeleton solve.');
            }}), /the maximum offset: refused as incomplete_result, where its arguments earn null/);
            refuses(withCore({computeStrips: () => {
                throw new Error('computeStrips could not trace a skeleton face: node 3 has no neighbours.');
            }}), /refused as untraceable_face, where its arguments earn null/);
            refuses(withCore({computeStrips: () => {
                throw new Error('something else');
            }}), /something else/);
        });

        it('fails where the three entries do not agree', () => {
            refuses(withCore({computeOffsetRingsDetailed: () => []}), /differs from the projection's rings/);
            refuses(withCore({computeOffsetRings: () => []}), /computeOffsetRings differs from the projection's rings/);
            refuses(withCore({computeOffsetRings: (result, offset) => {
                if (offset < 0) return [];
                return upstream.core.computeOffsetRings(result, offset);
            }}), /does not refuse as the projection does/);
        });

        it('fails where a callback is called otherwise than upstream says', () => {
            const calling = change => withCore({computeStrips: (result, options) => {
                change(options);
                return upstream.core.computeStrips(result, options);
            }});
            refuses(calling(options => options.classifyCorner?.(
                {vertex: {x: 0, y: 0}, previousEdgeIds: [], nextEdgeIds: []})), /classifier was called/);
            refuses(calling(options => options.sameLogicalStreet?.(0, 1)), /predicate was called otherwise/);
        });

        it('fails where a query changes the result it is asked of', () => {
            const {result} = hostile;
            const copy = {...hostile, result: {...result, graph: structuredClone(result.graph)}};
            let changed = false;
            refuses(withCore({computeStrips: (asked, options) => {
                if (!changed) asked.graph.exteriorWeights.push(7);
                changed = true;
                return upstream.core.computeStrips(asked, options);
            }}), /a query changed the result it was asked of/, copy);
        });

        it('fails on a ring segment between no two of its vertices, or an echo of another offset', () => {
            const projecting = change => withCore({projectOffsetWavefront: (result, offset) =>
                change(upstream.core.projectOffsetWavefront(result, offset))});
            const echoing = projection => ({...projection, offset: projection.offset + 1});
            refuses(projecting(echoing), /echoes another offset/);
            // The plain rings' entry is given the same rings, so that the entries agree and the ring alone is wrong.
            const shortened = ring => ({...ring, segments: ring.segments.slice(1)});
            refuses(withCore({
                projectOffsetWavefront: (result, offset) => {
                    const projection = upstream.core.projectOffsetWavefront(result, offset);
                    return {...projection, rings: projection.rings.map(shortened)};
                },
                computeOffsetRingsDetailed: (result, offset) =>
                    upstream.core.computeOffsetRingsDetailed(result, offset).map(shortened),
            }), /not between two of its own vertices/);
        });

        it('fails where a corner is not the one the graph describes', () => {
            refuses(withCore({computeStrips: (result, options) => {
                const {classifyCorner} = options;
                const lengthened = classifyCorner && (context =>
                    classifyCorner({...context, previousEdgeLength: context.previousEdgeLength + 1}));
                return upstream.core.computeStrips(result, {...options, classifyCorner: lengthened});
            }}), /is not the one upstream's graph describes/);
        });

        it('fails where a copy of core compiled anew answers otherwise, and the coverage sees no face walked', () => {
            const forged = {...upstream, freshSolver: math => {
                const fresh = upstream.freshSolver(math);
                const computeStrips = (result, options) => fresh.core.computeStrips(result, options).map(strip =>
                    ({...strip, supportingEdgeWeights: strip.supportingEdgeWeights.map(weight => weight + 1)}));
                return {...fresh, core: {...fresh.core, computeStrips}};
            }};
            assert.throws(() => recordGeometryCases(forged, [hostile]), /compiled anew answered otherwise/);
            assert.throws(() => observeFallbackWalks(upstream, () => 0), /no face walked/);
        });

        it('records an incomplete case as refused at every entry, and a sweep cell as digests alone', () => {
            const text = textOf(pathOfKind('incomplete'));
            assert.match(text, /^refused node_offsets incomplete_result\nrefused max_offset incomplete_result\n/m);
            assert.equal(text.match(/^refused incomplete_result$/gm).length, 2);
            const sweep = textOf(pathOfKind('sweep'));
            assert.match(sweep, /^digest node_offsets [0-9a-f]{16}$/m);
            assert.doesNotMatch(sweep, /^(ring|strip_|corner|street_calls|strip \d)/m);
        });
    });

    describe('the reader', () => {
        const holedPath = () => gathered.records.map(({item}) => geometryFile(item))
            .find(path => textOf(path).includes('strip_hole '));
        const cuts = {
            ...ENVELOPE_CUTS,
            'a surplus value': [text => text.replace(/^(ring_vertex 0 0 .*)$/m, '$1 1'), /a surplus value/],
            'a strip policy that is none': [text => text.replace(/^(strips \S+) plain$/m, '$1 plane'),
                /no strip policy 'plane'/],
            'a corner answer that is none': [text => text.replace(/^(corner 0 .*) none$/m, '$1 neither'),
                /no corner answer 'neither'/],
        };
        refusesEachCut('refuses a case with', cuts, () => textOf(hostilePath()), parseGeometryCase);

        it('refuses a refusal kind that is none, a digest that is no 16 digits and a hole out of place', () => {
            const incomplete = textOf(pathOfKind('incomplete'));
            assert.throws(() => parseGeometryCase(incomplete.replace('incomplete_result', 'oops')),
                /no refusal kind 'oops'/);
            assert.throws(() => parseGeometryCase(incomplete.replace('refused max_offset incomplete_result',
                'digest max_offset 0000000000000000')), /expected 'max_offset', found 'digest /);
            const sweep = textOf(pathOfKind('sweep'));
            assert.throws(() => parseGeometryCase(sweep.replace(/^(digest [0-9a-f]{15})[0-9a-f]$/m, '$1')),
                /not a digest/);
            const misplaced = textOf(holedPath()).replace(/^strip_hole (\d+) 0 /m, 'strip_hole $1 1 ');
            assert.throws(() => parseGeometryCase(misplaced), /a hole out of place/);
        });

        it('reads the index it was given back, and refuses a form that is none', () => {
            const index = textOf('index.txt');
            assert.deepEqual(parseGeometryIndex(index), gathered.index);
            assert.throws(() => parseGeometryIndex(index.replace(/^(case \S+ \S+) values$/m, '$1 valued')),
                /no form 'valued'/);
        });
    });
});

// The numeric vectors' gather, proof and reader, each refusal fired on a plant (oracle decision 42).
// Run: node tools/oracle/oracle_numeric.test.mjs [upstream-root]
import assert from 'node:assert/strict';
import {rmSync} from 'node:fs';
import {join} from 'node:path';
import {before, describe, it} from 'node:test';
import {writeUnder} from './corpus.mjs';
import {NUMERIC_DIRECTORY} from './data_sets.mjs';
import {gatherNumericGroups} from './numeric_corpus.mjs';
import {formatVectors, parseVectors, writeNumeric} from './numeric_format.mjs';
import {fusedMultiplyAdd, fusionDiffers} from './numeric_fusion.mjs';
import {underObservation} from './numeric_observation.mjs';
import {sortGroups} from './numeric_sort.mjs';
import {ENVELOPE_CUTS, ROOT, emptyDirectory, plantedCopy, refusesEachCut, rewrite} from './oracle_test_support.mjs';
import {UPSTREAM_COMMIT} from './pins.mjs';
import {NO_GOLDENS, compareTrees, proveNumeric} from './proof.mjs';
import {readPinnedSources} from './upstream_checkout.mjs';
import {NUMERIC_MODULES, loadUpstream} from './upstream_modules.mjs';

describe('the observation of Math.min and Math.max', () => {
    const unreachedBy = calls => underObservation(math => () => calls(math), (evaluate, unreached) =>
        unreached(evaluate, []));

    it('reports both sides of an extreme whose every call tied', () => {
        assert.deepEqual(unreachedBy(math => math.min(1, 1)),
            ['Math.min never gave its first operand', 'Math.min never gave its second operand']);
    });

    it('reports the side that no call gave, a tie being neither', () => {
        assert.deepEqual(unreachedBy(math => [math.max(1, 2), math.max(3, 3)]),
            ['Math.max never gave its first operand']);
    });

    it('reports nothing where each side was given, or no call had two operands', () => {
        assert.deepEqual(unreachedBy(math => [math.min(1, 2), math.min(2, 1), math.max(1, 2), math.max(2, 1)]), []);
        assert.deepEqual(unreachedBy(math => math.min(1, 2, 3)), []);
    });
});

describe('the numeric vectors', () => {
    const WINDOW = 1024;
    const SQUARE_ROOT = 'constants/square_root_of_two.vectors';
    const HYPOTENUSE = 'hypotenuse/hostile.vectors';
    let upstream;
    let groups;
    let written;

    before(() => {
        upstream = loadUpstream(ROOT, readPinnedSources(ROOT, UPSTREAM_COMMIT));
        groups = gatherNumericGroups(upstream, WINDOW);
        written = emptyDirectory('numeric');
        writeNumeric(groups, join(written, NUMERIC_DIRECTORY));
    });

    const planted = plant => plantedCopy(written, 'numeric-plant', plant);

    const failuresOf = copy => proveNumeric(upstream, copy, WINDOW);
    const plantedFile = (path, change) => failuresOf(planted(directory =>
        rewrite(directory, `${NUMERIC_DIRECTORY}/${path}`, change)));

    it('proves the unplanted vectors, and gives the same groups for any window', () => {
        assert.deepEqual(failuresOf(written), []);
        assert.deepEqual(gatherNumericGroups(upstream, 4 * WINDOW), groups);
    });

    it('fails on a changed result, a dropped vector and a changed index', () => {
        const changed = plantedFile(HYPOTENUSE, text => text.replace(/^(vector 40 .*) = .*$/m, '$1 = 7'));
        assert.ok(changed.some(failure => /^numeric\/hypotenuse\/hostile\.vectors: differs/.test(failure)));
        const dropped = plantedFile(HYPOTENUSE, text => text.replace('vectors 1521', 'vectors 1520'));
        assert.ok(dropped.some(failure => failure.startsWith('numeric/hypotenuse/hostile.vectors: ')));
        const indexed = plantedFile('index.txt',
            text => text.replace(/^files (\d+)$/m, (_line, count) => `files ${count - 1}`));
        assert.deepEqual(indexed, ['numeric/index.txt: differs from the live gather']);
    });

    it('decodes each double, and compares it by its bits and not by its spelling', () => {
        const EPSILON = 'constants/double_epsilon.vectors';
        const respelled = plantedFile(EPSILON, text => text.replace('2.220446049250313e-16', '2.2204460492503130e-16'));
        assert.deepEqual(respelled, []);
        const changed = plantedFile(EPSILON, text => text.replace('2.220446049250313e-16', '2.220446049250314e-16'));
        assert.deepEqual(changed, ['numeric/constants/double_epsilon.vectors: differs from the live gather']);
    });

    it('holds the group counts of decision 31', () => {
        const counts = new Map(groups.map(({primitive, group, vectors}) => [`${primitive}/${group}`, vectors.length]));
        const expected = {
            'hypotenuse/hostile': 1521, 'hypotenuse/boundary': 64, 'hypotenuse/fusion': 64, 'hypotenuse/random': 256,
            'direction_angle/hostile': 1521, 'direction_angle/boundary': 64, 'direction_angle/random': 256,
            'nearest_exponent/thresholds': 4092, 'nearest_exponent/binade_ends': 4092, 'power_of_two/powers': 2045,
            'sort_stably/short_answers': 67011, 'sort_stably/keys': 68,
        };
        for (const [file, count] of Object.entries(expected)) assert.equal(counts.get(file), count, file);
        // The sites are as many as upstream's strips give the roster's queries, which the geometry tests hold.
        assert.ok(counts.get('direction_angle/sites') > 1000);
    });

    it('holds the angles of the axes, both zeros, the infinities and equal magnitudes in direction_angle', () => {
        const {vectors} = groups.find(({primitive, group}) => primitive === 'direction_angle' && group === 'boundary');
        const angleOf = (x, y) => vectors.find(({inputs}) => Object.is(inputs[0], x) && Object.is(inputs[1], y))
            ?.results[0];
        assert.equal(vectors.length, 64);
        assert.ok(Object.is(angleOf(-0, 0), Math.PI));
        assert.ok(Object.is(angleOf(-0, -0), -Math.PI));
        assert.ok(Object.is(angleOf(0, -0), -0));
        assert.ok(Object.is(angleOf(0, 0), 0));
        assert.equal(angleOf(-1, 0), Math.PI);
        assert.equal(angleOf(0, -1), -Math.PI / 2);
        assert.equal(angleOf(-Infinity, 0), Math.PI);
        assert.equal(angleOf(Infinity, -Infinity), -Math.PI / 4);
        assert.equal(angleOf(-Number.MAX_VALUE, -Number.MAX_VALUE), -3 * Math.PI / 4);
    });

    it('detects a fused evaluation that differs, by exact arithmetic', () => {
        assert.equal(fusionDiffers([1 + 2 ** -27, 1 - 2 ** -27, -1, 1]), true);
        assert.equal(fusionDiffers([-1, 1, 1 + 2 ** -27, 1 - 2 ** -27]), true);
        assert.equal(fusionDiffers([1, 2, 3, 4]), false);
    });

    it('rounds a fused sum once where its products are subnormal or underflow', () => {
        // 2^-1075 + 2^-1074 is one and a half of the least subnormal, whose tie goes to two of them.
        assert.equal(fusedMultiplyAdd(2 ** -537, 2 ** -538, 2 ** -1074), 2 ** -1073);
        assert.equal(fusedMultiplyAdd(2 ** -540, 2 ** -540, 0), 0);
        assert.equal(fusedMultiplyAdd(-(2 ** -540), 2 ** -540, 0), -0);
        assert.equal(fusionDiffers([2 ** -537, 2 ** -538, 2 ** -537, 2 ** -537]), true);
        assert.equal(fusionDiffers([2 ** -600, 2 ** -600, 2 ** -600, 2 ** -600]), false);
    });

    it('keeps an infinite addend where only the unfused product overflows', () => {
        assert.equal(fusedMultiplyAdd(1e200, 1e200, -Infinity), -Infinity);
        assert.equal(fusedMultiplyAdd(Infinity, 1, -Infinity), NaN);
    });

    it('fails on a missing file and a surplus file', () => {
        const missing = failuresOf(planted(directory => rmSync(join(directory, NUMERIC_DIRECTORY, SQUARE_ROOT))));
        assert.ok(missing.includes('missing: numeric/constants/square_root_of_two.vectors'));
        const surplus = failuresOf(planted(directory =>
            writeUnder(directory, `${NUMERIC_DIRECTORY}/cross/planted.vectors`, 'planted\n')));
        assert.deepEqual(surplus, ['surplus: numeric/cross/planted.vectors']);
    });

    it('compares equal as a tree with its own copy', () => {
        assert.deepEqual(compareTrees(written, planted(() => {}), NO_GOLDENS), {failures: [], reports: []});
    });

    const SAMPLE = formatVectors({
        primitive: 'cross',
        group: 'sample',
        vectors: [{inputs: ['1', '0'], results: ['0']}, {inputs: ['0', '1'], results: ['0']}],
    });
    const CUTS = {
        ...ENVELOPE_CUTS,
        'an unknown format number': [
            text => text.replace('skeleton_numeric 1', 'skeleton_numeric 2'), /'2' where '1' belongs/],
        'a missing result': [text => text.replace('vector 1 0 1 = 0', 'vector 1 0 1 ='), /a missing value/],
        'no equals sign': [text => text.replace('vector 1 0 1 = 0', 'vector 1 0 1 0'), /not one '='/],
        'two equals signs': [text => text.replace('vector 1 0 1 = 0', 'vector 1 0 1 = = 0'), /not one '='/],
        'a spelling that is no value': [
            text => text.replace('vector 1 0 1 = 0', 'vector 1 0 1 = 0x1'), /not a value: '0x1'/],
        'a vector out of order': [text => text.replace('vector 1 ', 'vector 2 '), /'2' where '1' belongs/],
        'a missing vector': [text => text.replace('vector 1 0 1 = 0\n', ''), /expected 'vector', found 'end'/],
    };
    refusesEachCut('refuses', CUTS, () => SAMPLE, parseVectors);

    it('reads with LF or CRLF, and a constant with no input', () => {
        const constant = {primitive: 'constants', group: 'one', vectors: [{inputs: [], results: ['1']}]};
        assert.deepEqual(parseVectors(formatVectors(constant)), constant);
        assert.deepEqual(parseVectors(formatVectors(constant).replaceAll('\n', '\r\n')), constant);
    });

    /** An upstream whose instance under coverage has `plant` in place of its functions. */
    const observing = plant =>
        ({...upstream, freshNumeric: math => ({...upstream.freshNumeric(math), ...plant})});

    it('fails the gather where a branch has no vector', () => {
        const never = observing({isEndpointTouch: () => false});
        assert.throws(() => gatherNumericGroups(never, WINDOW), /is_endpoint_touch: no vector for the answer 1/);
    });

    it('fails the gather where upstream is not seen to run a function', () => {
        const unseen = observing({lateralOffset: () => 0});
        assert.throws(() => gatherNumericGroups(unseen, WINDOW), /lateral_offset: no vector for .*lateralOffset/);
    });

    it('fails the gather where V8 reports no blocks of a function', () => {
        const {lateralOffset} = upstream.numeric;
        // Called, and so compiled, before the coverage is opened.
        lateralOffset({x: 1, y: 0}, {x: 0, y: 1});
        assert.throws(() => gatherNumericGroups(observing({lateralOffset}), WINDOW),
            /lateral_offset: no vector for .*no block coverage of lateralOffset/);
    });

    it('fails the gather on an unrun block of a function that was compiled and called before it', () => {
        const module = NUMERIC_MODULES.find(path => path.endsWith('/intersection-edges.ts'));
        const sources = readPinnedSources(ROOT, UPSTREAM_COMMIT);
        const line = 'const basisLength = sizeOfVector(basisVector);';
        const branched = sources.get(module).replace(line, `${line}\n    if (basisLength < 0) return 0;`);
        assert.notEqual(branched, sources.get(module), 'the plant changed nothing');
        const branching = loadUpstream(ROOT, new Map(sources).set(module, branched));
        branching.numeric.lateralOffset({x: 1, y: 0}, {x: 0, y: 1});
        assert.throws(() => gatherNumericGroups(branching, WINDOW),
            /lateral_offset: no vector for .*blocks of lateralOffset never run/);
    });

    it('fails the sort where the encodings of an answer matrix give no one order', () => {
        const original = Array.prototype.toSorted;
        Array.prototype.toSorted = function toSorted(compare) {
            const order = original.call(this, compare);
            return this.length > 1 && Object.is(compare(1, 0), NaN) ? order.reverse() : order;
        };
        try {
            assert.throws(() => sortGroups(), /no one order/);
        } finally {
            Array.prototype.toSorted = original;
        }
    });

    it('fails where a threshold is not decision 16\'s', () => {
        const log2 = Math.log2;
        Math.log2 = value => log2(value) + (value === Math.SQRT2 ? 1 : 0);
        try {
            assert.throws(() => gatherNumericGroups(upstream, WINDOW), /binade/);
        } finally {
            Math.log2 = log2;
        }
    });
});

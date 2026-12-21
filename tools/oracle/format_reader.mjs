// Text to records, sharing no code with the writer but the bits of a double (double_bits.mjs): it owes the writer
// nothing but the format (oracle decisions 27, 28, 30 and 31). It refuses an unknown record or format number, a missing
// or surplus value and a file without `end`.

const WHOLE = /^(0|[1-9][0-9]*)$/;
const DECIMAL = /^-?(0|[1-9][0-9]*)(\.[0-9]+)?(e[+-][0-9]+)?$/;
const BITS = /^[0-9a-f]{16}$/;
const CASE_WORD = /^[a-z0-9_]+$/;
const SPECIAL_NUMBERS = new Map([['inf', Infinity], ['-inf', -Infinity], ['nan', NaN]]);
const REFUSAL_PLACES = {
    'non_finite_vertex': 'vertex',
    'weight_change_without_corner': 'vertex',
    'weight_not_finite_positive': 'edge',
};
const ORACLE_ELEMENTS = {offset: 'edge', clearance: 'node', direction: 'edge', rate: 'edge'};
/** `option winding`'s words, as the `normaliseWinding` each was written from. */
const WINDINGS = new Map([['normalise', true], ['as_given', false]]);
/** What `-` stands for where an id belongs. */
const ABSENT_ID = -1;

export function parseNumber(token) {
    const special = SPECIAL_NUMBERS.get(token);
    if (special !== undefined) return special;
    const value = DECIMAL.test(token) ? Number(token) : NaN;
    if (!Number.isFinite(value)) throw new Error(`not a number: '${token}'`);
    return value;
}

/** The values of one record, read left to right. */
function fieldsOf(tokens, line) {
    let at = 1;
    const fail = why => {
        throw new Error(`line ${line}: ${why}`);
    };
    const word = () => at < tokens.length ? tokens[at++] : fail('a missing value');
    const matching = (pattern, what) => {
        const token = word();
        return pattern.test(token) ? token : fail(`not ${what}: '${token}'`);
    };
    const whole = () => Number(matching(WHOLE, 'a count or id'));
    const number = () => parseNumber(word());
    const peek = () => tokens[at];
    /** `read`'s value, or `undefined` for `-`. */
    const optional = read => {
        if (tokens[at] !== '-') return read();
        at++;
        return undefined;
    };
    return {
        word,
        peek,
        whole,
        number,
        optional,
        fail,
        caseWord: () => matching(CASE_WORD, 'a suite or name'),
        bits: () => BigInt(`0x${matching(BITS, 'a bit pattern')}`),
        /** The 16 hexadecimal digits of a bit pattern or a digest, as their text. */
        hex: what => matching(BITS, what),
        /** A word of `allowed`, or a failure that says what it is not. */
        oneOf(allowed, what) {
            const token = word();
            return allowed.includes(token) ? token : fail(`no ${what} '${token}'`);
        },
        idOrAbsent: () => optional(whole) ?? ABSENT_ID,
        flag() {
            const token = word();
            return token === '0' || token === '1' ? token === '1' : fail(`not a flag: '${token}'`);
        },
        expect(expected) {
            const token = word();
            if (token !== String(expected)) fail(`'${token}' where '${expected}' belongs`);
        },
        list(read) {
            return Array.from({length: whole()}, read);
        },
        point() {
            return {x: number(), y: number()};
        },
        /** Every value left, as the one text they were. */
        rest() {
            const text = tokens.slice(at).join(' ');
            at = tokens.length;
            return text === '' ? fail('a missing value') : text;
        },
        end() {
            if (at < tokens.length) fail('a surplus value');
        },
    };
}

export function recordsOf(text) {
    const lines = text.split(/\r?\n/);
    if (lines.at(-1) === '') lines.pop();
    let at = 0;
    const nextIs = kind => at < lines.length && lines[at].split(' ')[0] === kind;
    /** Takes the next record, a `kind` whose first values are `lead`, and requires `read` to use all the others. */
    const take = (kind, lead, read) => {
        if (!nextIs(kind)) throw new Error(`line ${at + 1}: expected '${kind}', found '${lines[at] ?? 'the end'}'`);
        const fields = fieldsOf(lines[at].split(' '), at + 1);
        at++;
        for (const value of lead) fields.expect(value);
        const value = read(fields);
        fields.end();
        return value;
    };
    return {
        nextIs,
        take,
        finish() {
            take('end', [], () => {});
            if (at < lines.length) throw new Error(`line ${at + 1}: a record after 'end'`);
        },
    };
}

/** `count` records of one kind, each naming its place after `lead`. */
export function takeEach(records, kind, count, lead, read) {
    return Array.from({length: count}, (_unused, i) => records.take(kind, [...lead, i], read));
}

/** The records of one kind that follow, for as long as the next is one, none of them naming its place. */
export function takeWhile(records, kind, read) {
    const taken = [];
    while (records.nextIs(kind)) taken.push(records.take(kind, [], read));
    return taken;
}

/**
 * The records of one kind that follow, for as long as the next is one, each naming its place after `lead`. `then` makes
 * each item of what `read` gave, and may read the records that belong under it.
 */
export function takeEachWhile(records, kind, lead, read, then = value => value) {
    const taken = [];
    while (records.nextIs(kind)) {
        taken.push(then(records.take(kind, [...lead, taken.length], read), taken.length));
    }
    return taken;
}

/** The `cases` record's count, then as many `case` records, each read by `read`. */
export function readCases(records, read) {
    const count = records.take('cases', [], fields => fields.whole());
    return Array.from({length: count}, () => records.take('case', [], read));
}

const defined = object => Object.fromEntries(Object.entries(object).filter(([, value]) => value !== undefined));

/**
 * One kind's records of a block, applied to `state`: ids ascend within the bounds, and an id at or beyond the upper
 * bound is forgotten.
 */
function applyRecords(records, kind, state, [lower, upper], parse) {
    if (upper < lower) throw new Error(`${kind}: no ids lie from ${lower} to below ${upper}`);
    let previous = lower - 1;
    const readRecord = fields => {
        const id = fields.whole();
        if (id <= previous || id >= upper) fields.fail(`${kind} ${id} is out of place`);
        previous = id;
        state.set(id, parse(fields));
    };
    while (records.nextIs(kind)) records.take(kind, [], readRecord);
    for (const id of state.keys()) {
        if (id >= upper) state.delete(id);
    }
}

/** Every value from the lower to the upper bound, so that a record never given is a missing value. */
function valuesWithin(kind, state, [lower, upper]) {
    return Array.from({length: upper - lower}, (_unused, i) => {
        if (!state.has(lower + i)) throw new Error(`${kind} ${lower + i} is missing`);
        return state.get(lower + i);
    });
}

/**
 * Reads blocks of changed records (decision 28). `kinds` holds each kind's bounds and parser, in the grammar's order.
 * What it answers reads one block and gives the whole state after it, by kind.
 */
function blockReader(records, kinds) {
    const held = Object.entries(kinds).map(([kind, {within, parse}]) => ({kind, within, parse, state: new Map()}));
    return counts => Object.fromEntries(held.map(({kind, within, parse, state}) => {
        const bounds = within(counts);
        applyRecords(records, kind, state, bounds, parse);
        return [kind, valuesWithin(kind, state, bounds)];
    }));
}

const nodeIds = ({nodeCount}) => [0, nodeCount];
const edgeIds = ({edgeCount}) => [0, edgeCount];
const interiorIds = ({exterior, edgeCount}) => [exterior, edgeCount];
const acceptedIds = ({acceptedCount}) => [0, acceptedCount];

function readLoop(records, k) {
    const count = records.take('loop', [k], fields => fields.whole());
    const vertices = takeEach(records, 'vertex', count, [k], fields => fields.point());
    const weights = records.take('weights', [k], fields => fields.optional(() => fields.list(fields.number)));
    return defined({vertices, weights});
}

function readWinding(fields) {
    return fields.optional(() => {
        const word = fields.word();
        return WINDINGS.has(word) ? WINDINGS.get(word) : fields.fail(`no winding '${word}'`);
    });
}

export function readInput(records) {
    const loopCount = records.take('loops', [], fields => fields.whole());
    if (loopCount === 0) throw new Error('a case has no outline');
    const [outline, ...holes] = Array.from({length: loopCount}, (_unused, k) => readLoop(records, k));
    const optionalNumber = fields => fields.optional(fields.number);
    const perceptualFloor = records.take('option', ['perceptual_floor'], optionalNumber);
    const noiseFloor = records.take('option', ['noise_floor'], optionalNumber);
    const normaliseWinding = records.take('option', ['winding'], readWinding);
    return {
        vertices: outline.vertices,
        options: defined({
            weights: outline.weights,
            holes: holes.length > 0 ? holes : undefined,
            perceptualFloor,
            noiseFloor,
            normaliseWinding,
        }),
    };
}

const hyphenated = word => word.replaceAll('_', '-');
/** A kind as the files spell it. */
export const underscored = word => word.replaceAll('-', '_');

export function readRefusal(fields) {
    const kind = fields.word();
    const loop = fields.optional(fields.whole);
    const index = fields.optional(() => {
        const place = fields.word();
        if (!Object.hasOwn(REFUSAL_PLACES, kind) || place !== REFUSAL_PLACES[kind]) {
            fields.fail(`${kind} has no ${place} index`);
        }
        return fields.whole();
    });
    return defined({kind: hyphenated(kind), loop, index});
}

function readDiagnostic(fields) {
    const word = fields.word();
    if (word !== 'causality_violation') return {kind: hyphenated(word)};
    const oracle = fields.word();
    if (!Object.hasOwn(ORACLE_ELEMENTS, oracle)) fields.fail(`no causality oracle '${oracle}'`);
    fields.expect(ORACLE_ELEMENTS[oracle]);
    return {kind: hyphenated(word), oracle, elementId: fields.whole(), magnitude: fields.number()};
}

export function readLoopMap(records, k) {
    return {
        // An absent id is a removed vertex.
        vertexToNode: records.take('vertex_to_node', [k], fields => fields.list(fields.idOrAbsent)),
        edgeToEdge: records.take('edge_to_edge', [k], fields => fields.list(fields.whole)),
        reversed: records.take('reversed', [k], fields => fields.flag()),
    };
}

const SNAPSHOT_KINDS = {
    node: {within: nodeIds, parse: fields => fields.point()},
    in: {within: nodeIds, parse: fields => fields.list(fields.whole)},
    out: {within: nodeIds, parse: fields => fields.list(fields.whole)},
    edge: {within: edgeIds, parse: fields => ({source: fields.whole(), basisVector: fields.point()})},
    target: {within: edgeIds, parse: fields => fields.optional(fields.whole)},
    interior: {
        within: interiorIds,
        parse: fields => ({
            clockwiseExteriorEdgeIndex: fields.whole(),
            widdershinsExteriorEdgeIndex: fields.whole(),
            length: fields.number(),
        }),
    },
    max_offset: {within: interiorIds, parse: fields => fields.optional(fields.number)},
    culled: {within: interiorIds, parse: fields => fields.flag()},
};

/** The whole graph after one block. `shared` holds what the file states once for every snapshot. */
function readSnapshot(records, readBlock, s, shared) {
    const {numExteriorNodes, exteriorWeights, loops} = shared;
    const [nodeCount, edgeCount] = records.take('snapshot', [s], fields => [fields.whole(), fields.whole()]);
    const read = readBlock({nodeCount, edgeCount, exterior: numExteriorNodes});
    return {
        nodes: read.node.map((position, id) => ({id, position, inEdges: read.in[id], outEdges: read.out[id]})),
        edges: read.edge.map(({source, basisVector}, id) =>
            defined({id, source, target: read.target[id], basisVector})),
        numExteriorNodes,
        interiorEdges: read.interior.map((interior, i) => defined({
            id: numExteriorNodes + i,
            ...interior,
            maxOffset: read.max_offset[i],
            culled: read.culled[i] || undefined,
        })),
        exteriorWeights,
        loops,
    };
}

/** The loop table: its count and each loop's span. */
export function readLoopTable(records) {
    const count = records.take('loop_table', [], fields => fields.whole());
    return takeEach(records, 'loop_span', count, [], fields => ({start: fields.whole(), count: fields.whole()}));
}

/** The diagnostics: their count and each one. */
export function readDiagnostics(records) {
    const count = records.take('diagnostics', [], fields => fields.whole());
    return takeEach(records, 'diagnostic', count, [], readDiagnostic);
}

/** The `outcome` record: upstream's refusal, or `undefined` where its word is `success`. */
export function readOutcome(records, success) {
    return records.take('outcome', [], fields => {
        const word = fields.word();
        if (word === 'refused') return readRefusal(fields);
        return word === success ? undefined : fields.fail(`no outcome '${word}'`);
    });
}

export const readNormalisation = records => records.take('normalisation', [], fields => ({
    centre: fields.point(),
    toUnitScale: fields.number(),
    fromUnitScale: fields.number(),
    degenerateExtent: fields.flag(),
}));

/** A solved case's public result, without `detail` and `context` (decision 15). */
function readStepped(records, inputLoopCount) {
    const complete = records.take('complete', [], fields => fields.flag());
    const normalisation = readNormalisation(records);
    const loopMaps = Array.from({length: inputLoopCount}, (_unused, k) => readLoopMap(records, k));
    const diagnostics = readDiagnostics(records);
    const numExteriorNodes = records.take('exterior_nodes', [], fields => fields.whole());
    const exteriorWeights = records.take('exterior_weights', [], fields => fields.list(fields.number));
    const loops = readLoopTable(records);
    const [snapshotCount, firstFailed] = records.take('snapshots', [], fields =>
        [fields.whole(), fields.optional(fields.whole)]);
    if (snapshotCount === 0) throw new Error('a solved case has no snapshot');
    const readBlock = blockReader(records, SNAPSHOT_KINDS);
    const shared = {numExteriorNodes, exteriorWeights, loops};
    const snapshots = Array.from({length: snapshotCount}, (_unused, s) => readSnapshot(records, readBlock, s, shared));
    const result = {
        graph: snapshots.at(-1),
        complete,
        diagnostics,
        normalisation,
        weights: exteriorWeights,
        loopMaps,
    };
    return {snapshots, result, firstFailedSnapshot: firstFailed ?? null};
}

export function parseCase(text) {
    const records = recordsOf(text);
    records.take('skeleton_case', [1], () => {});
    const input = readInput(records);
    const refusal = readOutcome(records, 'solved');
    const loopCount = 1 + (input.options.holes?.length ?? 0);
    const outcome = refusal === undefined ? {stepped: readStepped(records, loopCount)} : {refusal};
    records.finish();
    return {...input, outcome};
}

const TRACE_KINDS = {
    position: {within: nodeIds, parse: fields => fields.point()},
    max_offset: {within: interiorIds, parse: fields => fields.optional(fields.number)},
    accepted: {within: acceptedIds, parse: fields => fields.flag()},
    link: {within: interiorIds, parse: fields => [fields.idOrAbsent(), fields.idOrAbsent()]},
};

/** `exterior` counts the exterior edges, whose ids come first and which have no offset bound and no link. */
function readBoundary(records, readBlock, s, exterior) {
    const [nodeCount, edgeCount, acceptedCount] = records.take('boundary', [s],
        fields => [fields.whole(), fields.whole(), fields.whole()]);
    const inputCount = records.take('inputs', [], fields => fields.whole());
    const inputs = takeEach(records, 'input', inputCount, [], fields => fields.list(fields.whole));
    const read = readBlock({nodeCount, edgeCount, acceptedCount, exterior});
    const afterExterior = (absent, values) => [...new Array(exterior).fill(absent), ...values];
    return {
        inputs,
        positions: read.position,
        maxOffsets: afterExterior(undefined, read.max_offset),
        accepted: read.accepted,
        wavefront: {
            clockwiseNeighbour: afterExterior(ABSENT_ID, read.link.map(([clockwise]) => clockwise)),
            widdershinsNeighbour: afterExterior(ABSENT_ID, read.link.map(([, widdershins]) => widdershins)),
        },
    };
}

export function parseTrace(text) {
    const records = recordsOf(text);
    records.take('skeleton_trace', [1], () => {});
    const count = records.take('boundaries', [], fields => fields.whole());
    const exterior = records.take('exterior', [], fields => fields.whole());
    const readBlock = blockReader(records, TRACE_KINDS);
    const boundaries = Array.from({length: count}, (_unused, s) => readBoundary(records, readBlock, s, exterior));
    records.finish();
    return boundaries;
}

/** The lines that say what an index was exported from, under its first line (oracle decision 6). */
export function readProvenance(records) {
    records.take('upstream', [], fields => fields.word());
    records.take('runtime', ['node'], fields => {
        fields.word();
        fields.expect('v8');
        fields.word();
        fields.word();
        fields.word();
    });
    records.take('compiler', ['typescript'], fields => {
        fields.word();
        fields.word();
    });
}

/** The index's cases, in its order. */
export function parseIndex(text) {
    const records = recordsOf(text);
    records.take('skeleton_index', [1], () => {});
    readProvenance(records);
    const cases = readCases(records, fields => ({
        suite: fields.caseWord(),
        name: fields.caseWord(),
        authority: fields.word(),
        roster: fields.word(),
        title: fields.rest(),
    }));
    records.finish();
    return cases;
}

/** `numbers.txt`'s lines: each spelling, read as a number, beside its bit pattern. */
export function parseNumbers(text) {
    const records = recordsOf(text);
    records.take('skeleton_numbers', [1], () => {});
    const numbers = [];
    while (records.nextIs('number')) {
        numbers.push(records.take('number', [], fields => ({value: fields.number(), bits: fields.bits()})));
    }
    records.finish();
    return numbers;
}

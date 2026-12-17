// Text to records, sharing no code with the writer: it owes the writer nothing but the format (oracle decisions 27,
// 28, 30 and 31). It refuses an unknown record or format number, a missing or surplus value and a file without `end`.

const WHOLE = /^(0|[1-9][0-9]*)$/;
const DECIMAL = /^-?(0|[1-9][0-9]*)(\.[0-9]+)?(e[+-][0-9]+)?$/;
const SPECIAL_NUMBERS = new Map([['inf', Infinity], ['-inf', -Infinity], ['nan', NaN]]);
const REFUSAL_PLACES = {
    'non_finite_vertex': 'vertex',
    'weight_change_without_corner': 'vertex',
    'weight_not_finite_positive': 'edge',
};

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
    const whole = () => {
        const token = word();
        return WHOLE.test(token) ? Number(token) : fail(`not a count or id: '${token}'`);
    };
    const number = () => parseNumber(word());
    return {
        word,
        whole,
        number,
        fail,
        flag() {
            const token = word();
            return token === '0' || token === '1' ? token === '1' : fail(`not a flag: '${token}'`);
        },
        expect(expected) {
            const token = word();
            if (token !== String(expected)) fail(`'${token}' where '${expected}' belongs`);
        },
        /** `read`'s value, or `undefined` for `-`. */
        optional(read) {
            if (tokens[at] !== '-') return read();
            at++;
            return undefined;
        },
        list(read) {
            return Array.from({length: whole()}, read);
        },
        point() {
            return {x: number(), y: number()};
        },
        end() {
            if (at < tokens.length) fail('a surplus value');
        },
    };
}

/** A file's records, taken in order. */
function recordsOf(text) {
    const lines = text.split(/\r?\n/);
    if (lines.at(-1) === '') lines.pop();
    let at = 0;
    const nextIs = kind => at < lines.length && lines[at].split(' ')[0] === kind;
    /** Takes the next record, which must be a `kind`, and requires `read` to use all its values. */
    const take = (kind, read) => {
        if (!nextIs(kind)) throw new Error(`line ${at + 1}: expected '${kind}', found '${lines[at] ?? 'the end'}'`);
        const fields = fieldsOf(lines[at].split(' '), at + 1);
        at++;
        const value = read(fields);
        fields.end();
        return value;
    };
    return {
        nextIs,
        take,
        finish() {
            take('end', () => {});
            if (at < lines.length) throw new Error(`line ${at + 1}: a record after 'end'`);
        },
    };
}

/** `count` records of one kind, each naming its place after `lead`. */
function takeEach(records, kind, count, lead, read) {
    return Array.from({length: count}, (_unused, i) => records.take(kind, fields => {
        for (const value of lead) fields.expect(value);
        fields.expect(i);
        return read(fields);
    }));
}

const defined = object => Object.fromEntries(Object.entries(object).filter(([, value]) => value !== undefined));

/**
 * Reads blocks of changed records (decision 28). `parsers` holds each kind's reader, in the grammar's order. A block
 * applies its records to the state before it, forgets ids at and beyond its bound, and answers with every value from
 * its lower to its upper bound, so that a record never given is a missing value.
 */
function blockReader(records, parsers) {
    const held = new Map(Object.keys(parsers).map(kind => [kind, new Map()]));

    function apply(kind, lower, upper) {
        const state = held.get(kind);
        let previous = -1;
        while (records.nextIs(kind)) {
            records.take(kind, fields => {
                const id = fields.whole();
                if (id <= previous || id < lower || id >= upper) fields.fail(`${kind} ${id} is out of place`);
                previous = id;
                state.set(id, parsers[kind](fields));
            });
        }
        for (const id of state.keys()) {
            if (id >= upper) state.delete(id);
        }
    }

    function values(kind, lower, upper) {
        const state = held.get(kind);
        return Array.from({length: upper - lower}, (_unused, i) => {
            if (!state.has(lower + i)) throw new Error(`${kind} ${lower + i} is missing`);
            return state.get(lower + i);
        });
    }

    return {
        apply,
        values,
        lowestId: kind => Math.min(...held.get(kind).keys()),
    };
}

function readLoop(records, k) {
    const count = records.take('loop', fields => {
        fields.expect(k);
        return fields.whole();
    });
    const vertices = takeEach(records, 'vertex', count, [k], fields => fields.point());
    const weights = records.take('weights', fields => {
        fields.expect(k);
        return fields.optional(() => fields.list(fields.number));
    });
    return defined({vertices, weights});
}

function readOption(records, name, read) {
    return records.take('option', fields => {
        fields.expect(name);
        return read(fields);
    });
}

function readInput(records) {
    const loopCount = records.take('loops', fields => fields.whole() || fields.fail('a case has no outline'));
    const [outline, ...holes] = Array.from({length: loopCount}, (_unused, k) => readLoop(records, k));
    const optionalNumber = fields => fields.optional(fields.number);
    const perceptualFloor = readOption(records, 'perceptual_floor', optionalNumber);
    const noiseFloor = readOption(records, 'noise_floor', optionalNumber);
    const winding = readOption(records, 'winding', fields => {
        const word = fields.word();
        return word === 'normalise' || word === 'as_given' ? word : fields.fail(`no winding '${word}'`);
    });
    return {
        vertices: outline.vertices,
        options: defined({
            weights: outline.weights,
            holes: holes.length > 0 ? holes : undefined,
            perceptualFloor,
            noiseFloor,
            normaliseWinding: winding === 'as_given' ? false : undefined,
        }),
    };
}

const hyphenated = word => word.replaceAll('_', '-');

function readRefusal(fields) {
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
    fields.expect(oracle === 'clearance' ? 'node' : 'edge');
    return {kind: hyphenated(word), oracle, elementId: fields.whole(), magnitude: fields.number()};
}

function readLoopMap(records, k) {
    const ofLoop = (kind, read) => records.take(kind, fields => {
        fields.expect(k);
        return read(fields);
    });
    return {
        // `-` is a removed vertex, upstream's -1.
        vertexToNode: ofLoop('vertex_to_node', fields => fields.list(() => fields.optional(fields.whole) ?? -1)),
        edgeToEdge: ofLoop('edge_to_edge', fields => fields.list(fields.whole)),
        reversed: ofLoop('reversed', fields => fields.flag()),
    };
}

const SNAPSHOT_PARSERS = {
    node: fields => fields.point(),
    in: fields => fields.list(fields.whole),
    out: fields => fields.list(fields.whole),
    edge: fields => ({source: fields.whole(), basisVector: fields.point()}),
    target: fields => fields.optional(fields.whole),
    interior: fields => ({
        clockwiseExteriorEdgeIndex: fields.whole(),
        widdershinsExteriorEdgeIndex: fields.whole(),
        length: fields.number(),
    }),
    max_offset: fields => fields.optional(fields.number),
    culled: fields => fields.flag(),
};

/** The whole graph after one block. `shared` holds what the file states once for every snapshot. */
function readSnapshot(records, blocks, s, shared) {
    const {numExteriorNodes, exteriorWeights, loops} = shared;
    const [nodeCount, edgeCount] = records.take('snapshot', fields => {
        fields.expect(s);
        return [fields.whole(), fields.whole()];
    });
    const bounds = {
        node: [0, nodeCount],
        in: [0, nodeCount],
        out: [0, nodeCount],
        edge: [0, edgeCount],
        target: [0, edgeCount],
        interior: [numExteriorNodes, edgeCount],
        max_offset: [numExteriorNodes, edgeCount],
        culled: [numExteriorNodes, edgeCount],
    };
    for (const kind of Object.keys(SNAPSHOT_PARSERS)) blocks.apply(kind, ...bounds[kind]);
    const read = Object.fromEntries(Object.entries(bounds).map(([kind, range]) => [kind, blocks.values(kind, ...range)]));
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

/** A solved case's public result, without `detail` and `context` (decision 15). */
function readStepped(records, inputLoopCount) {
    const complete = records.take('complete', fields => fields.flag());
    const normalisation = records.take('normalisation', fields => ({
        centre: fields.point(),
        toUnitScale: fields.number(),
        fromUnitScale: fields.number(),
        degenerateExtent: fields.flag(),
    }));
    const loopMaps = Array.from({length: inputLoopCount}, (_unused, k) => readLoopMap(records, k));
    const diagnosticCount = records.take('diagnostics', fields => fields.whole());
    const diagnostics = takeEach(records, 'diagnostic', diagnosticCount, [], readDiagnostic);
    const numExteriorNodes = records.take('exterior_nodes', fields => fields.whole());
    const exteriorWeights = records.take('exterior_weights', fields => fields.list(fields.number));
    const loopCount = records.take('loop_table', fields => fields.whole());
    const loops = takeEach(records, 'loop_span', loopCount, [],
        fields => ({start: fields.whole(), count: fields.whole()}));
    const [snapshotCount, firstFailed] = records.take('snapshots', fields =>
        [fields.whole(), fields.optional(fields.whole)]);
    if (snapshotCount === 0) throw new Error('a solved case has no snapshot');
    const blocks = blockReader(records, SNAPSHOT_PARSERS);
    const shared = {numExteriorNodes, exteriorWeights, loops};
    const snapshots = Array.from({length: snapshotCount}, (_unused, s) => readSnapshot(records, blocks, s, shared));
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
    records.take('skeleton_case', fields => fields.expect(1));
    const input = readInput(records);
    const refusal = records.take('outcome', fields => {
        const word = fields.word();
        if (word === 'refused') return readRefusal(fields);
        return word === 'solved' ? undefined : fields.fail(`no outcome '${word}'`);
    });
    const loopCount = 1 + (input.options.holes?.length ?? 0);
    const outcome = refusal === undefined ? {stepped: readStepped(records, loopCount)} : {refusal};
    records.finish();
    return {...input, outcome};
}

const TRACE_PARSERS = {
    position: fields => fields.point(),
    max_offset: fields => fields.optional(fields.number),
    accepted: fields => fields.flag(),
    link: fields => [fields.optional(fields.whole) ?? -1, fields.optional(fields.whole) ?? -1],
};

/**
 * The trace does not state the exterior edge count: the exterior ids are those below the first id given an offset
 * bound, and every later bound and link is held to that count.
 */
function readBoundary(records, blocks, s, exterior) {
    const [nodeCount, edgeCount, acceptedCount] = records.take('boundary', fields => {
        fields.expect(s);
        return [fields.whole(), fields.whole(), fields.whole()];
    });
    const inputCount = records.take('inputs', fields => fields.whole());
    const inputs = takeEach(records, 'input', inputCount, [], fields => fields.list(fields.whole));
    blocks.apply('position', 0, nodeCount);
    blocks.apply('max_offset', exterior.count ?? 0, edgeCount);
    exterior.count ??= Math.min(blocks.lowestId('max_offset'), edgeCount);
    blocks.apply('accepted', 0, acceptedCount);
    blocks.apply('link', exterior.count, edgeCount);
    const links = blocks.values('link', exterior.count, edgeCount);
    const none = value => new Array(exterior.count).fill(value);
    return {
        inputs,
        positions: blocks.values('position', 0, nodeCount),
        maxOffsets: [...none(undefined), ...blocks.values('max_offset', exterior.count, edgeCount)],
        accepted: blocks.values('accepted', 0, acceptedCount),
        wavefront: {
            clockwiseNeighbour: [...none(-1), ...links.map(([clockwise]) => clockwise)],
            widdershinsNeighbour: [...none(-1), ...links.map(([, widdershins]) => widdershins)],
        },
    };
}

export function parseTrace(text) {
    const records = recordsOf(text);
    records.take('skeleton_trace', fields => fields.expect(1));
    const count = records.take('boundaries', fields => fields.whole());
    const blocks = blockReader(records, TRACE_PARSERS);
    const exterior = {count: undefined};
    const boundaries = Array.from({length: count}, (_unused, s) => readBoundary(records, blocks, s, exterior));
    records.finish();
    return boundaries;
}

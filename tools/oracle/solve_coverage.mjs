// The block coverage of the solves (single-loop proof decision 5): every block of the functions that node 7 ports must
// be seen reached by upstream running the single-loop cases, or stand on the reviewed list of `solve_unreached.mjs`.
// Nothing of upstream's conditions is restated; a block is reached because upstream was seen to run it. V8 reports only
// the functions it compiled, so a function that no case called is a block of its own, `(never called)`. Upstream's
// `checkWavefront` is read at every boundary of the session's solves, which may not breach where a solve completes.
import {withPreciseCoverage} from './coverage_session.mjs';
import {BOUNDARY_NAMING} from './boundary_shapes.mjs';
import {ANONYMOUS, NEVER_CALLED, SOLVER_FILES, UNREACHED_BLOCKS} from './solve_unreached.mjs';
import {namingCase, recordCase} from './solve_record.mjs';
import {isSolverInstance, pathOfScript, straightSkeleton} from './upstream_modules.mjs';

/** How many characters of a block's own text name it on the reviewed list. */
const BLOCK_NAME_LENGTH = 40;

/** A block's identity: its file, the function it lies in and its name there. */
export const blockKey = ({file, fn, block}) => `${file}|${fn}|${block}`;

const fileOf = url => SOLVER_FILES.find(file => pathOfScript(url).endsWith(straightSkeleton(file)));
const isSolverScript = url => isSolverInstance(url) && fileOf(url) !== undefined;

const isStrictlyInside = (inner, outer) => outer.startOffset <= inner.startOffset && inner.endOffset <= outer.endOffset
    && (outer.startOffset < inner.startOffset || inner.endOffset < outer.endOffset);

const outermost = ranges => ranges.filter(inner => !ranges.some(outer => isStrictlyInside(inner, outer)));

/** Each zero-count range of each function, with the name of the function it lies in. */
const zeroRangesOf = functions => functions.flatMap(({functionName, ranges}) => ranges
    .filter(({count}) => count === 0)
    .map(range => ({fn: functionName === '' ? ANONYMOUS : functionName, ...range})));

/** A block's own text, whitespace collapsed, as far as it names the block. */
const textOf = (text, {startOffset, endOffset}) =>
    text.slice(startOffset, endOffset).replace(/\s+/g, ' ').trim().slice(0, BLOCK_NAME_LENGTH);

const countsOf = names => names.reduce((counts, name) => counts.set(name, (counts.get(name) ?? 0) + 1), new Map());

/** The initialiser that a declaration names its function by, as V8 names `const f = () => {}` `f`. */
const isFunctionValue = (ts, node) => node !== undefined && (ts.isArrowFunction(node) || ts.isFunctionExpression(node));

/**
 * The names of the functions that a JavaScript `source` declares, one per declaration, V8's way: a function, a method,
 * and a variable or property that holds a function. Anonymous functions are not among them.
 */
function declaredFunctionNames(ts, path, source) {
    const file = ts.createSourceFile(path, source, ts.ScriptTarget.ESNext, true);
    const names = [];
    const visit = node => {
        const holdsFunction = (ts.isVariableDeclaration(node) || ts.isPropertyAssignment(node))
            && isFunctionValue(ts, node.initializer);
        const isDeclaration = ts.isFunctionDeclaration(node) || ts.isMethodDeclaration(node);
        const isNamed = node.name !== undefined && ts.isIdentifier(node.name);
        if ((holdsFunction || isDeclaration) && isNamed) names.push(node.name.text);
        ts.forEachChild(node, visit);
    };
    visit(file);
    return names;
}

/** A block for each declaration of a function that V8 reported no function of the name for. */
function neverCalledBlocks(file, functions, declared) {
    const reported = countsOf(functions.map(({functionName}) => functionName));
    return [...countsOf(declared)].flatMap(([fn, count]) =>
        Array.from({length: Math.max(0, count - (reported.get(fn) ?? 0))}, () => ({file, fn, block: NEVER_CALLED})));
}

/** The blocks with a second or later block of the same function and text numbered, so that each has its own name. */
function numbered(blocks) {
    const seen = new Map();
    return blocks.map(held => {
        const key = blockKey(held);
        const count = (seen.get(key) ?? 0) + 1;
        seen.set(key, count);
        return count === 1 ? held : {...held, block: `${held.block} #${count}`};
    });
}

/**
 * The blocks that no case ran, file by file: each outermost zero-count range in source order, as `{file, fn, block}`,
 * where `fn` names the function it lies in and `block` begins its own text, then each function never called.
 */
function zeroBlocks(scripts, upstream) {
    return numbered(SOLVER_FILES.flatMap(file => {
        const path = straightSkeleton(file);
        const functions = scripts.find(script => fileOf(script.url) === file)?.functions ?? [];
        const source = upstream.transpiledSource(path);
        const ran = outermost(zeroRangesOf(functions)).toSorted((a, b) => a.startOffset - b.startOffset)
            .map(range => ({file, fn: range.fn, block: textOf(source, range)}));
        const declared = declaredFunctionNames(upstream.typescript, path, source);
        return [...ran, ...neverCalledBlocks(file, functions, declared)];
    }));
}

/**
 * `view` with upstream's `checkWavefront` read at every boundary that its probe observes, and what it finds of the solve
 * under way in `found`.
 */
function withWavefrontChecked(view) {
    const found = [];
    const {probe} = view;
    const setWavefrontProbe = installed => probe.setWavefrontProbe(installed && {
        stepBoundary: (context, inputs) => {
            installed.stepBoundary(context, inputs);
            found.push(...probe.checkWavefront(context, inputs));
        },
    });
    return {found, checked: {...view, probe: {...probe, setWavefrontProbe}}};
}

/** Fails where a solve that completed breaches the wavefront at a boundary; one that did not may. */
function assertNoBreachInACompleteSolve({outcome}, breaches) {
    const isComplete = 'stepped' in outcome && outcome.stepped.result.complete;
    if (isComplete && breaches.length > 0) throw new Error(`a complete solve breaches the wavefront: ${breaches[0]}`);
}

/** The blocks of the ported functions that `items` leave unreached, solved in one instance of the solver. */
export function unreachedBlocksOf(upstream, items) {
    return withPreciseCoverage(isSolverScript, take => {
        const {found, checked} = withWavefrontChecked({...upstream, ...upstream.freshSolver()});
        take();
        for (const item of items) {
            const record = recordCase(checked, item, BOUNDARY_NAMING);
            namingCase(item, () => assertNoBreachInACompleteSolve(record, found.splice(0)), BOUNDARY_NAMING);
        }
        return zeroBlocks(take(), upstream);
    });
}

/**
 * The failures of the coverage: a block that no case ran and no reviewed entry accounts for, and a reviewed entry that
 * accounts for no unreached block, which says a case now reaches what the list excuses.
 */
export function findGaps(unreached, reviewed) {
    const unreachedKeys = new Set(unreached.map(blockKey));
    const reviewedKeys = new Set(reviewed.map(blockKey));
    const unaccounted = unreached.filter(block => !reviewedKeys.has(blockKey(block)))
        .map(({file, fn, block}) => `${file}: ${fn}: no case reaches '${block}', and the reviewed list has no entry`);
    const stale = reviewed.filter(entry => !unreachedKeys.has(blockKey(entry)))
        .map(({file, fn, block}) => `the reviewed list names ${file}: ${fn}: '${block}', which is reached or absent`);
    return [...unaccounted, ...stale];
}

export const findCoverageGaps = (upstream, items) => findGaps(unreachedBlocksOf(upstream, items), UNREACHED_BLOCKS);

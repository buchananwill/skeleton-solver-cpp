// The upstream checkout: its refusals, its state, and the pinned blobs (oracle decisions 1 to 5). Nothing here writes.
import {execFileSync} from 'node:child_process';
import {statSync} from 'node:fs';
import {dirname, resolve} from 'node:path';
import {fileURLToPath} from 'node:url';

export const REPOSITORY = resolve(dirname(fileURLToPath(import.meta.url)), '..', '..');
/** The sibling directory an operation reads when it is given no upstream root (decision 38). */
export const DEFAULT_UPSTREAM = resolve(REPOSITORY, '..', 'procedural-geometry-ideas');
/** Upstream's two packages, by the name their modules import each other by. */
export const PACKAGE_ROOTS = {
    '@proc-geo/core': 'packages/core/src',
    '@proc-geo/test-fixtures': 'packages/test-fixtures/src',
};
export const TSCONFIG = 'tsconfig.base.json';
/** Every blob the four loaded modules can reach, and the digest test whose pins the proof reads. */
const PINNED_PATHS = [...Object.values(PACKAGE_ROOTS), 'packages/core/tests', TSCONFIG];
const STATUS = ['status', '--porcelain=v1', '-z', '--untracked-files=all', '--ignore-submodules=none'];

/** This process's environment less the variables whose name, in upper case, `dropped` accepts. */
export function environmentWithout(dropped) {
    return Object.fromEntries(Object.entries(process.env).filter(([key]) => !dropped(key.toUpperCase())));
}

function git(root, args, input) {
    // The C locale, so that Git's refusal reads as `isRepositoryRoot` expects it.
    const env = {...environmentWithout(key => key.startsWith('GIT_')), LC_ALL: 'C'};
    return execFileSync('git',
        ['--no-replace-objects', '--no-optional-locks', '-c', 'core.fsmonitor=false', '-C', root, ...args],
        {env, input, maxBuffer: 1 << 28, stdio: ['pipe', 'pipe', 'pipe']});
}

function isRepositoryRoot(root) {
    if (!statSync(root, {throwIfNoEntry: false})?.isDirectory()) return false;
    try {
        // At the root of a working tree the prefix is empty.
        return git(root, ['rev-parse', '--is-inside-work-tree', '--show-prefix']).toString() === 'true\n\n';
    } catch (error) {
        // Only Git's answer that no repository is here is a refusal. Dubious ownership, a broken configuration and a
        // missing Git are failures.
        if (error instanceof Error && String(error.stderr).includes('not a git repository')) return false;
        throw error;
    }
}

const readHead = root => git(root, ['rev-parse', 'HEAD']);

export function checkoutRefusal(root, commit) {
    if (!isRepositoryRoot(root)) return 'not_repository_root';
    if (readHead(root).toString().trim() !== commit) return 'wrong_commit';
    const entries = git(root, STATUS).toString().split('\0').filter(Boolean);
    return entries.every(entry => entry.startsWith('?? Saved/')) ? null : 'dirty';
}

/** `HEAD` and the status bytes, which an operation compares before and after (decision 5). */
export function readCheckoutState(root) {
    return Buffer.concat([readHead(root), git(root, STATUS)]);
}

export function assertCheckoutUnchanged(root, before) {
    if (!readCheckoutState(root).equals(before)) throw new Error("upstream's HEAD or status changed");
}

/** The entries of `ls-tree -r -z`: "<mode> <type> <oid>\t<path>", each ended by NUL. */
function parseTree(output) {
    return output.toString().split('\0').filter(Boolean).map(line => {
        const [meta, path] = line.split('\t');
        return {oid: meta.split(' ')[2], path};
    });
}

/**
 * The text of each entry, by path, from the answers of `cat-file --batch` in the order asked: each is
 * "<oid> <type> <size>\n", that many bytes, then "\n".
 */
export function parseBatch(batch, entries) {
    let at = 0;
    return new Map(entries.map(({oid, path}) => {
        const headerEnd = batch.indexOf('\n', at);
        const [answered, type, size] = batch.subarray(at, headerEnd).toString().split(' ');
        if (answered !== oid || type !== 'blob') throw new Error(`no blob for ${path}`);
        const start = headerEnd + 1;
        const end = start + Number(size);
        if (!/^[0-9]+$/.test(size) || batch[end] !== 0x0a) throw new Error(`no ${size} bytes for ${path}`);
        at = end + 1;
        return [path, batch.toString('utf8', start, end)];
    }));
}

export function readPinnedSources(root, commit) {
    const entries = parseTree(git(root, ['ls-tree', '-r', '-z', commit, '--', ...PINNED_PATHS]));
    return parseBatch(git(root, ['cat-file', '--batch'], entries.map(entry => `${entry.oid}\n`).join('')), entries);
}

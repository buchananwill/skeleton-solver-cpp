// The upstream checkout: its refusals, its state, and the pinned blobs (oracle decisions 1 to 5). Nothing here writes.
import {execFileSync} from 'node:child_process';

/** Every blob the four loaded modules can reach, and the digest test whose pins the proof reads. */
const PINNED_PATHS = ['packages/core/src', 'packages/core/tests', 'packages/test-fixtures/src', 'tsconfig.base.json'];
const STATUS = ['status', '--porcelain=v1', '-z', '--untracked-files=all', '--ignore-submodules=none'];

function git(root, args, input) {
    const env = Object.fromEntries(Object.entries(process.env).filter(([key]) => !key.toUpperCase().startsWith('GIT_')));
    return execFileSync('git',
        ['--no-replace-objects', '--no-optional-locks', '-c', 'core.fsmonitor=false', '-C', root, ...args],
        {env, input, maxBuffer: 1 << 28, stdio: ['pipe', 'pipe', 'pipe']});
}

function isRepositoryRoot(root) {
    try {
        // At the root of a working tree the prefix is empty.
        return git(root, ['rev-parse', '--is-inside-work-tree', '--show-prefix']).toString() === 'true\n\n';
    } catch (error) {
        // An exit status is Git's own refusal; anything else, a missing git among them, is a failure.
        if (typeof error.status === 'number') return false;
        throw error;
    }
}

export function checkoutRefusal(root, commit) {
    if (!isRepositoryRoot(root)) return 'not_repository_root';
    if (git(root, ['rev-parse', 'HEAD']).toString().trim() !== commit) return 'wrong_commit';
    const entries = git(root, STATUS).toString().split('\0').filter(Boolean);
    return entries.every(entry => entry.startsWith('?? Saved/')) ? null : 'dirty';
}

/** `HEAD` and the status bytes, which an operation compares before and after (decision 5). */
export function readCheckoutState(root) {
    return Buffer.concat([git(root, ['rev-parse', 'HEAD']), git(root, STATUS)]);
}

export function readPinnedSources(root, commit) {
    const entries = git(root, ['ls-tree', '-r', '-z', commit, '--', ...PINNED_PATHS])
        .toString().split('\0').filter(Boolean).map(line => {
            const [meta, path] = line.split('\t');
            return {oid: meta.split(' ')[2], path};
        });
    const batch = git(root, ['cat-file', '--batch'], entries.map(entry => `${entry.oid}\n`).join(''));
    const sources = new Map();
    let at = 0;
    // Each answer is "<oid> <type> <size>\n", that many bytes, then "\n".
    for (const {oid, path} of entries) {
        const headerEnd = batch.indexOf('\n', at);
        const [answered, type, size] = batch.subarray(at, headerEnd).toString().split(' ');
        if (answered !== oid || type !== 'blob') throw new Error(`no blob for ${path} at ${commit}`);
        const end = headerEnd + 1 + Number(size);
        sources.set(path, batch.subarray(headerEnd + 1, end).toString('utf8'));
        at = end + 1;
    }
    return sources;
}

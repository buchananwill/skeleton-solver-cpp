// What an export is pinned to (oracle decisions 1 and 6). Moving a pin is a commit of its own (decision 43).
export const UPSTREAM_COMMIT = '6ae0121522a3c5b3b97389ca10457d404b31f8b6';
// Windows and the Linux workspace give the same bytes but for the runtime line, which names the platform (SSC.D634).
export const RUNTIME = {node: '24.6.0', v8: '13.6.233.10-node.24', platforms: ['win32', 'linux'], arch: 'x64'};
export const COMPILER = {
    version: '5.9.3',
    sha256: '3ae902c92cc44dace175c0e69e13a4b0899f6983c6121d76b9ab8dd5795e7675', // of lib/typescript.js
};

const { getDefaultConfig } = require('expo/metro-config')
const path = require('path')

const projectRoot = __dirname
const repoRoot = path.resolve(projectRoot, '..')

const config = getDefaultConfig(projectRoot)

// The shared /components folder is linked via `file:../components` in
// package.json and shows up as a symlink in mobile/node_modules/components.
// Metro resolves the symlink to its real path before walking up for nested
// imports, so we register mobile/node_modules as an explicit lookup root.
// Keep hierarchical lookup enabled so nested packages (e.g. expo-asset inside
// expo/) still resolve normally.
config.watchFolders = [path.resolve(repoRoot, 'components')]
config.resolver.unstable_enableSymlinks = true
config.resolver.unstable_enablePackageExports = true
config.resolver.nodeModulesPaths = [path.resolve(projectRoot, 'node_modules')]

module.exports = config

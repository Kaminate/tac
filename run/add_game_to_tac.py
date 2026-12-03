# Adds game folders to the vs2026-local preset in CMakeUserPresets.json (gitignored), so they build
# along with tac. Creates the file and the preset if they don't exist yet.
#
# usage:
#   py run/add_game_to_tac.py <path_to_my_game> [<path_to_another_game> ...]
#
# Each path must be a folder with a CMakeLists.txt. The games end up in TAC_EXTRA_PROJECT_DIRS
# (see src/CMakeLists.txt). Afterwards, configure with run/run_vs2026.bat, which picks the
# vs2026-local preset when CMakeUserPresets.json exists.

import json
import os
import sys

tac_root      = os.path.dirname( os.path.dirname( os.path.abspath( __file__ ) ) ) # This file is in tac/run
presets_path  = os.path.join( tac_root, 'CMakeUserPresets.json' )
preset_name   = 'vs2026-local'
var_name      = 'TAC_EXTRA_PROJECT_DIRS'

def normalize( path ):
  return os.path.abspath( path ).replace( '\\', '/' ) # CMake paths use forward slashes

def same_path( a, b ):
  return os.path.normcase( normalize( a ) ) == os.path.normcase( normalize( b ) )

def load_presets():
  if not os.path.exists( presets_path ):
    return { 'version': 9, 'configurePresets': [] }

  with open( presets_path, encoding='utf-8' ) as f:
    return json.load( f )

def get_local_preset( presets ):
  configure_presets = presets.setdefault( 'configurePresets', [] )
  for preset in configure_presets:
    if preset.get( 'name' ) == preset_name:
      return preset

  preset = { 'name': preset_name, 'inherits': 'vs2026' }
  configure_presets.append( preset )
  return preset

def main():
  game_paths = sys.argv[ 1: ]
  if not game_paths:
    print( 'usage: py run/add_game_to_tac.py <path_to_my_game> [<path_to_another_game> ...]' )
    return 1

  for game_path in game_paths:
    if not os.path.isfile( os.path.join( game_path, 'CMakeLists.txt' ) ):
      print( f'error: no CMakeLists.txt in {normalize( game_path )}' )
      return 1

  presets = load_presets()
  preset = get_local_preset( presets )
  cache_variables = preset.setdefault( 'cacheVariables', {} )

  # A cache variable is either "value" or { "type": ..., "value": ... }
  var = cache_variables.get( var_name, '' )
  value = var.get( 'value', '' ) if isinstance( var, dict ) else var
  dirs = [ d.strip() for d in value.split( ';' ) if d.strip() ]

  added = False
  for game_path in game_paths:
    if any( same_path( d, game_path ) for d in dirs ):
      print( f'already added: {normalize( game_path )}' )
    else:
      dirs.append( normalize( game_path ) )
      print( f'added: {normalize( game_path )}' )
      added = True

  if not added:
    return 0

  value = ';'.join( dirs )
  if isinstance( var, dict ):
    var[ 'value' ] = value
  else:
    cache_variables[ var_name ] = value

  with open( presets_path, 'w', encoding='utf-8', newline='\n' ) as f:
    json.dump( presets, f, indent=2 )
    f.write( '\n' )

  print( f'updated {presets_path}' )
  print( f'next: run run/run_vs2026.bat, or cmake --preset {preset_name}' )
  return 0

sys.exit( main() )

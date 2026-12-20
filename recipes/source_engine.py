#!/usr/bin/env python3
"""Execute reviewed, local SDK recipes as an unprivileged user."""
import argparse, json, os, re, subprocess, sys
from pathlib import Path

def plan(recipe, revision, dest, source):
    if not re.fullmatch(r'[0-9a-fA-F]{40}', revision):
        raise ValueError('A reviewed full Git commit SHA is required')
    if not recipe.get('steps'): raise ValueError('No source recipe for this provider')
    if not recipe['url'].startswith('https://github.com/'): raise ValueError('Unsupported repository')
    env = dict(os.environ)
    for key, value in recipe.get('environment', {}).items():
        env[key] = value.replace('${sdk}', str(dest)).replace('${source}', str(source)).replace('${PATH}', os.environ.get('PATH',''))
    commands = [(source.parent, ['git','clone','--',recipe['url'],str(source)]), (source,['git','checkout','--detach',revision])]
    for step in recipe['steps']:
        cwd = (source / step.get('cwd','.')).resolve()
        if not cwd.is_relative_to(source.resolve()): raise ValueError('Invalid recipe working directory')
        argv = [x.replace('${sdk}',str(dest)).replace('${source}',str(source)) for x in step['argv']]
        if not argv or argv[0] in ('sudo','pkexec','su'): raise ValueError('Invalid recipe command')
        commands.append((cwd,argv))
    return commands,env

def main():
    p=argparse.ArgumentParser(); p.add_argument('action',choices=['plan','install']); p.add_argument('platform'); p.add_argument('revision'); p.add_argument('dest',type=Path); p.add_argument('source',type=Path); a=p.parse_args()
    if not re.fullmatch('[a-z0-9-]+',a.platform): raise ValueError('Invalid platform')
    recipe=json.loads((Path(__file__).parent/'sdks'/ (a.platform+'.json')).read_text())
    if recipe['id']!=a.platform: raise ValueError('Recipe mismatch')
    dest=a.dest.absolute(); source=a.source.absolute()
    revision=a.revision or recipe.get('recommended_revision','')
    commands,env=plan(recipe,revision,dest,source)
    print('Reviewed source commit:',revision,flush=True)
    for cwd,argv in commands: print(str(cwd),json.dumps(argv),flush=True)
    if a.action=='plan': return
    if os.geteuid()==0: raise ValueError('Do not execute SDK source recipes as root')
    if dest.exists() or source.exists(): raise ValueError('Existing SDK/source; refusing overwrite')
    source.parent.mkdir(parents=True,exist_ok=True); dest.parent.mkdir(parents=True,exist_ok=True)
    for cwd,argv in commands: subprocess.run(argv,cwd=cwd,env=env,check=True)
    if recipe.get('source_is_sdk'): source.rename(dest)
    if not dest.is_dir(): raise ValueError('Installer did not produce SDK directory')
if __name__=='__main__':
    try: main()
    except Exception as e: print(e,file=sys.stderr); sys.exit(1)

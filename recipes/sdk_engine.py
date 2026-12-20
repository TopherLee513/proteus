#!/usr/bin/env python3
"""Resolve reviewed SDK recipes; never execute remote scripts as root."""
import argparse, json, platform, re, sys, urllib.request
from pathlib import Path

def select(releases, machine, host_system='Linux'):
    aliases={'x86_64':('x86_64','amd64','x64'), 'aarch64':('aarch64','arm64'),
             'arm64':('arm64','aarch64')}.get(machine,())
    if not aliases: raise ValueError('Unsupported host architecture: '+machine)
    if host_system=='Linux': host_names=('linux','ubuntu','debian','fedora','archlinux')
    elif host_system=='Darwin': host_names=('macos','darwin')
    else: raise ValueError('Automatic selection is not supported on '+host_system+'; Windows users can use PSPDEV under WSL')
    for release in releases:
        if release.get('draft') or release.get('prerelease'): continue
        matches=[]
        for a in release.get('assets',[]):
            n=a['name'].lower(); digest=a.get('digest') or ''
            host_asset=any(re.search(r'(?<![a-z0-9])'+x+r'(?![a-z0-9])',n) for x in host_names)
            if not host_asset or not any(re.search(r'(?<![a-z0-9])'+x+r'(?![a-z0-9])',n) for x in aliases): continue
            if not n.endswith(('.tar.gz','.tar.xz','.tar.bz2','.zip','.tgz')): continue
            if not re.fullmatch(r'sha256:[0-9a-fA-F]{64}',digest): continue
            url=a['browser_download_url']
            if not url.startswith('https://github.com/'): continue
            matches.append((url,digest[7:]))
        if len(matches)>1: raise ValueError('Ambiguous release assets; choose manually')
        if matches: return matches[0]
    raise ValueError('No unambiguous Linux host archive with published SHA256; use manual archive installation')

def main():
    p=argparse.ArgumentParser(); p.add_argument('platform'); p.add_argument('--fixture'); args=p.parse_args()
    if not re.fullmatch(r'[a-z0-9-]+',args.platform): raise ValueError('Invalid platform')
    recipe=json.loads((Path(__file__).parent/'sdks'/ (args.platform+'.json')).read_text())
    if recipe['id']!=args.platform: raise ValueError('Recipe ID mismatch')
    if recipe.get('group') or recipe.get('package_group'): raise ValueError('Use official package manager for this provider')
    repo=re.fullmatch(r'https://github\.com/([\w.-]+/[\w.-]+?)(?:\.git)?',recipe['url'])
    if not repo: raise ValueError('No GitHub release source')
    host_system=platform.system()
    if args.fixture: releases=json.loads(Path(args.fixture).read_text())
    else:
        req=urllib.request.Request('https://api.github.com/repos/'+repo[1]+'/releases?per_page=10',headers={'Accept':'application/vnd.github+json','User-Agent':'ProteusSDK'})
        with urllib.request.urlopen(req,timeout=30) as response: releases=json.load(response)
    print(*select(releases,platform.machine(),host_system),sep='\n')
if __name__=='__main__':
    try: main()
    except Exception as e: print(str(e),file=sys.stderr); sys.exit(1)

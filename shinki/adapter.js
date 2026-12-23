export function open(module,query,host) {
  const m=module.instance(), fs=m.FS;
  m.audioRate=host.sampleRate;
  fs.mkdir('/game');
  function mount(path,bytes) {
    if(path.split('/').some(x=>!x||x==='.'||x==='..'||x.includes('\\'))) throw Error('Invalid path');
    const file='/game/'+path;
    fs.mkdirTree(file.slice(0,file.lastIndexOf('/')));
    fs.writeFile(file,bytes);
  }
  host.paths.forEach((name,i)=>{
    if(!/^[^/]+\.(iso|cso|pbp|chd|elf|prx)$/i.test(name) && !name.startsWith('PSP_GAME/'))return;
    const bytes=new Uint8Array(host.files[i].size);
    if(host.readAt(i,0,bytes)!==bytes.length)throw Error('Short read');
    mount(name,bytes);
  });
  // Loose PBP homebrew can save alongside its executable on host0:.
  const sidecars='.shinki/ppsspp/host0/';
  const isSave=name=>/^[^/\\]+\.sav$/i.test(name);
  for(const [name, bytes] of host.saves) {
    if(name.startsWith(sidecars) && isSave(name.slice(sidecars.length)))
      mount(name.slice(sidecars.length),bytes);
    else if(name.startsWith('.shinki/ppsspp/'))mount(name,bytes);
  }
  function flush() {
    const base='/game/.shinki/ppsspp/';
    function collect(dir) {
      if(!fs.analyzePath(base+dir).exists)return;
      for(const name of fs.readdir(base+dir)){
        if(name==='.'||name==='..')continue;
        const path=dir+name;
        if(fs.isDir(fs.stat(base+path).mode))collect(path+'/');
        else {
          const bytes=fs.readFile(base+path), key='.shinki/ppsspp/'+path;
          const prior=host.saves.find(([p])=>p===key)?.[1];
          if(!prior||prior.length!==bytes.length||bytes.some((v,i)=>v!==prior[i])) host.write(key,bytes);
        }
      }
    }
    collect('');
    for(const name of fs.readdir('/game')) {
      if(!isSave(name) || !fs.isFile(fs.lstat('/game/'+name).mode))continue;
      const key=sidecars+name, bytes=fs.readFile('/game/'+name);
      const prior=host.saves.find(([p])=>p===key)?.[1];
      if(!prior||prior.length!==bytes.length||bytes.some((v,i)=>v!==prior[i]))host.write(key,bytes);
    }
  }
  return module.openSession(host,{flush});
}

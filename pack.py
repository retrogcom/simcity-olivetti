"""Build a self-contained native DOS installer using the version 09 source recipes."""
from io import BytesIO
from pathlib import Path
from zipfile import ZipFile,ZipInfo,ZIP_DEFLATED
import argparse,json,hashlib,shutil,struct,subprocess,sys,zlib
HERE=Path(__file__).resolve().parent
PROFILES=("E110","M24110","M110","E112","M24INST","M112")
def readzip(data):
    with ZipFile(BytesIO(data)) as z:
        assert z.testzip() is None
        return {n:z.read(n) for n in z.namelist()}
def archive(files):
    buf=BytesIO()
    with ZipFile(buf,"w",ZIP_DEFLATED) as z:
        for name,data in sorted(files.items()):
            i=ZipInfo(name,(1980,1,1,0,0,0));i.compress_type=ZIP_DEFLATED;z.writestr(i,data)
    return buf.getvalue()
def replace(t,a,b):
    assert t.count(a)==1,a
    return t.replace(a,b)
def adapt(folder,mono):
    path=folder/("scminst.asm" if mono else "scinst.asm")
    t=path.read_text().replace("DOS 3.3 or newer","DOS 3.1 or newer").replace("    cmp ah,3\n","    cmp ah,10\n")
    t=replace(t,"    mov bx,1000h\n    mov ah,4ah\n    int 21h\n    jnc .memory_ok\n    jmp failed\n.memory_ok:","    ; Controller allocated this 64 KiB work segment.")
    t=replace(t,"    mov si,recipe_spec\n    call verify_spec","    ; Controller has already checked the selected recipe CRC.")
    t=replace(t,"    mov dx,recipe_spec+8\n    mov ax,3d00h", "    mov bx,[cs:44h]\n    mov ah,45h")
    for offset in ("24+MZ_HEADER_BYTES","24"):
        # Select only the two seeks on recipe_handle, not font/CPI disk offsets.
        a="    xor cx,cx\n    mov dx,"+offset+"\n    mov ax,4200h"
        t=replace(t,a,"    mov cx,[cs:48h]\n    mov dx,[cs:46h]\n    add dx,"+offset+"\n    adc cx,0\n    mov ax,4200h")
    t=replace(t,"exit_dos:\n    mov ah,4ch\n    int 21h","exit_dos:\n    jmp far [cs:4ah]")
    if not mono:
        t=t.replace("Run PLAY to play, SETVIDEO to select the renderer.","Run SETTINGS to select video, then SIMCITY to play.")
        start=t.index("    mov dx,tmp_flag\n");end=t.index("    mov dx,tmp_exe\n",start)
        t=t[:start]+t[end:]
        t=replace(t,"    mov dx,tmp_flag\n    mov di,out_flag\n    call rename_new\n","")
        t=replace(t,"collision_names dw tmp_exe,tmp_cfg,tmp_flag,out_exe,out_cfg,out_flag,0","collision_names dw tmp_exe,tmp_cfg,out_exe,out_cfg,0")
        t=replace(t,".search:\n    jc .prompt",".search:\n    jc .beside")
        t=replace(t,".explicit:\n    call try_cpi","""    ; The installer's own directory is checked after DOS PATH.
.beside:
    mov si,current_cpi
    mov di,cpi_path
    push ds
    pop es
    mov cx,8
    rep movsb
    call try_cpi
    jnc .done
    push ds
    push cs
    pop es
    lds si,[cs:40h]
    mov di,cpi_path
    mov cx,127
.copy:
    lodsb
    stosb
    or al,al
    loopnz .copy
    pop ds
    or al,al
    jnz .prompt
.explicit:
    call try_cpi""")
        t=replace(t,"prepare_fonts:","current_cpi db 'EGA.CPI',0\nprepare_fonts:")
        t=replace(t,"    jnc .done\n    call fontpath_next","    jc .next_path\n    jmp .done\n.next_path:\n    call fontpath_next")
        t=replace(t,"    jne .raw\n    cmp byte [explicit_cpi]","    je .use_cpi\n    jmp .raw\n.use_cpi:\n    cmp byte [explicit_cpi]")
        t=replace(t,"Path to EGA.CPI (blank cancels)","EGA.CPI folder or filename (blank cancels)")
        t=replace(t,".explicit:\n    call try_cpi",".explicit:\n    call try_font_location")
        t=replace(t,"    stosb\n    call try_cpi\n    jnc .done","    stosb\n    call try_font_location\n    jnc .done")
        t=replace(t,"try_cpi:", """; Accept either a file or a DOS directory, including drive-relative C:.
try_font_location:
    call try_cpi
    jnc .return
    mov di,cpi_path
.scan:
    cmp byte [di],0
    je .suffix
    inc di
    jmp .scan
.suffix:
    cmp di,cpi_path
    je .invalid
    cmp byte [di-1],5ch
    je .leaf
    cmp byte [di-1],'/'
    je .leaf
    cmp byte [di-1],':'
    je .leaf
    cmp di,cpi_path+119
    ja .invalid
    mov byte [di],5ch
    inc di
.leaf:
    cmp di,cpi_path+120
    ja .invalid
    mov si,current_cpi
    push ds
    pop es
    mov cx,8
    rep movsb
    jmp try_cpi
.invalid:
    stc
.return:
    ret
try_cpi:""")
        meta=folder/"metadata.inc";m=meta.read_text()
        i=m.index("db 'SETTINGS.COM',0");start=m.rindex("\ndw ",0,i)+1
        end=m.index("\n",m.index("db 'SIMCITY.COM',0",i))+1
        meta.write_text(m[:start]+m[end:])
    # Replace phase-specific usage strings so every DOS message uses the public command.
    import re
    t=re.sub(r"(?m)^msg_usage db [^\n]+","msg_usage db 'Usage: INSTALL [/COLOUR or /MONO] [/C] [path-to-EGA.CPI or /F]',13,10,'$'",t)
    t=re.sub(r"(?m)^msg_done db [^\n]+","msg_done db '[####] Installed. Run SETTINGS to select video.',13,10,'       Start Olivetti modes with SIMCITY. SIMCITY.EXE starts the original game.',13,10,'$'",t)
    path.write_text(t)
    return path
def keyboard_recipe(src,working,folder,ident,model,payload,blocks,assembler,rebuild):
    import re
    old_code=(working/"keyboard.bin").read_bytes()
    assert payload.count(old_code)==1
    off=payload.index(old_code)
    definitions={"LOAD_OFFSET":off,"PROBE_OFFSET":len(payload)}
    if model.get("keyboard_e110"):definitions["E110"]=1
    code=rebuild.assemble(assembler,HERE/"keyboard.asm",working/"mouse13.bin",**definitions)
    assert code[:4]==old_code[:4], "Installer and classifier entry points moved"
    # Install uses the original far-call sites. The detector lives beyond any artwork.
    prefix=code[:len(old_code)]
    tail=code[len(payload)-off:]
    revised=bytearray(payload)
    revised[off:off+len(old_code)]=prefix
    shim=model["shim_offset"]
    assert struct.unpack_from("<H",payload,shim+2)[0]==(len(payload)+15)//16
    struct.pack_into("<H",revised,shim+2,(len(payload)+len(tail)+15)//16)
    header=bytes.fromhex(model["mz_header_hex"])
    raw=model["raw_bytes"]
    base=raw-len(payload)
    assert any(o.get("payload_offset")==0 and o["at"]==base for o in model["operations"])
    size=len(header)+raw+len(tail)
    new_header=bytearray(header)
    struct.pack_into("<HH",new_header,2,size%512,(size+511)//512)
    model["mz_header_hex"]=new_header.hex()
    model["raw_bytes"]+=len(tail)
    model["operations"].append(dict(kind=1,at=raw,size=len(tail),payload_offset=len(payload)))
    recipe=rebuild.recipe(model,revised+tail,blocks)
    assert len(recipe)<65536
    # Apply the known byte differences to both expected output CRCs. This
    # preserves verification for each font variant without embedding game data.
    delta=bytearray(len(header)+raw)
    delta[:len(header)]=bytes(a^b for a,b in zip(header,new_header))
    delta[len(header)+base:]=bytes(a^b for a,b in zip(payload,revised))
    correction=zlib.crc32(delta)^zlib.crc32(bytes(len(delta)))
    def adjust(row):
        old=int.from_bytes(bytes(map(int,row.group(1).split(","))),"little")
        crc=zlib.crc32(tail,old^correction)
        return "db "+",".join(map(str,crc.to_bytes(4,"little")))
    meta=folder/"metadata.inc"
    t=meta.read_text()
    a=t.index("output_digests:");b=t.index("_specs:",a) if "variant_font_digests:" not in t[a:] else t.index("variant_font_digests:",a)
    t=t[:a]+re.sub(r"(?m)^db ([0-9,]+)$",adjust,t[a:b])+t[b:]
    t=re.sub(r"RAW_BYTES equ [0-9]+",f"RAW_BYTES equ {model['raw_bytes']}",t)
    t=re.sub(r"RECIPE_OPS equ [0-9]+",f"RECIPE_OPS equ {len(model['operations'])}",t)
    t=re.sub(r"(recipe_spec:\s*dw )\d+,0\s*db [\d,]+",lambda m:m[1]+str(len(recipe))+",0\ndb "+",".join(map(str,zlib.crc32(recipe).to_bytes(4,"little"))),t)
    meta.write_text(t)
    source=folder/("scminst.asm" if ident in ("M110","M112") else "scinst.asm")
    t=source.read_text()
    def config(m):
        seg=max(int(m[1],16),(model["raw_bytes"]+15)//16)
        assert seg<=0x4e00
        return f"%define CONFIG_SEG 0{seg:x}h"
    source.write_text(re.sub(r"%define CONFIG_SEG ([0-9a-fA-F]+)h",config,t))
    return recipe

def build(src,output,assembler):
    output.mkdir(parents=True,exist_ok=True)
    def assemble(source,out,include=None):
        target=output/out
        subprocess.run([str(assembler),"-f","bin","-I",str(include or source.parent)+"/","-o",str(target),str(source)],cwd=output,check=True,stdout=subprocess.DEVNULL)
        return target.read_bytes()
    # The distributed base source rebuilds the exact render recipes and launchers.
    sys.path.insert(0,str(src))
    import rebuild
    manifest=json.loads((src/"source-manifest.json").read_text())
    assert all(hashlib.sha256((src/n).read_bytes()).hexdigest()==h for n,h in manifest["files"].items())
    parts=bytearray();desc=[]
    for ident in PROFILES:
        model=json.loads((src/f"recipe-source/{ident}.json").read_text())
        working=output/ident
        payload,blocks=rebuild.native_parts(src,working,ident,model,assembler)
        recipe=rebuild.recipe(model,payload,blocks)
        assert hashlib.sha256(recipe).hexdigest()==model["recipe_sha256"] and len(recipe)<65536
        folder=working/"dos";shutil.copytree(src/"dos"/ident,folder,dirs_exist_ok=True)
        recipe=keyboard_recipe(src,working,folder,ident,model,payload,blocks,assembler,rebuild)
        engine=assemble(adapt(folder,ident in ("M110","M112")),ident+".bin")
        assert len(engine)<0xff00 and engine[-32768:]==bytes(32768)
        # The controller clears the segment. Omit the 32 KiB empty I/O buffer.
        if ident in ("E110","E112"):desc.append("profiles_"+ident[1:]+":")
        for chunk in (engine[:-32768],recipe):
            desc.extend([f"dd 32+image_end+{len(parts)}",f"dw {len(chunk)}",f"dd {zlib.crc32(chunk)}"])
            parts.extend(chunk)
    tmp=output/"includes";tmp.mkdir(exist_ok=True)
    for n in ("cpu.inc","crc32.inc"):shutil.copyfile(src/"dos/SCINST"/n,tmp/n)
    keyboard=(HERE/"keyboard.asm").read_text()
    keyboard=replace(keyboard,"org 100h","; included in controller")
    (tmp/"mouse.inc").write_text("%define CHECKER 1\n"+keyboard)
    desc.append("fronts:")
    frontbytes=[]
    for cmd,source in (("SIMCITY","launch"),("SETTINGS","settings")):
        data=assemble(src/f"dos/front/{source}.asm",cmd+".COM")
        assert hashlib.sha256(data).hexdigest()==manifest["front"][cmd] and len(data)<4096
        if cmd=="SETTINGS":
            original=src/"dos/front/settings.asm"
            menu=original.read_text().replace("Olivetti 640x400 Monochrome","Olivetti monochrome (640x400)")
            import re
            for label in ("mono_name","colour_name"):
                menu,count=re.subn(r"(?m)^("+label+r": db ')([^']+)(')",lambda m:m[1]+("  "+m[2].strip()).ljust(43)+m[3],menu)
                assert count==1
            revised=output/"settings11.asm"
            revised.write_text(menu)
            data=assemble(revised,"SETTINGS.COM",original.parent)
        shutil.copyfile(output/(cmd+".COM"),tmp/(cmd+".COM"))
        desc.extend([f"dw name_{cmd},data_{cmd},{len(data)}",f"dd {zlib.crc32(data)}","db 0,0"])
        frontbytes.extend([f"name_{cmd} db '{cmd}.COM',0",f'data_{cmd}: incbin "{cmd}.COM"'])
    (tmp/"directory.inc").write_text("\n".join(desc+frontbytes)+"\n")
    stub=assemble(HERE/"install.asm","controller.bin",tmp)
    image_len=32+len(stub)
    # The MZ loader reads only the controller; the overlay stays on disk.
    header=struct.pack("<16H",0x5a4d,image_len%512,(image_len+511)//512,0,2,0,1,0,len(stub),0,0,0,0x1c,0,0,0)
    exe=header+stub+bytes(parts)
    (output/"INSTALL.EXE").write_bytes(exe)
    return exe
def main():
    ap=argparse.ArgumentParser();ap.add_argument("--base",type=Path)
    ap.add_argument("--assembler",type=Path,required=True);ap.add_argument("--out",type=Path,required=True)
    a=ap.parse_args();out=a.out.resolve();base=a.base.resolve() if a.base else None;yasm=a.assembler.resolve()
    src=out/"source"
    prev=readzip(base.read_bytes()) if base else {}
    if "SCMVSRC.ZIP" in prev:
        assert hashlib.sha256(base.read_bytes()).hexdigest()=="8321f1fb7e437f420b4b16b764c8cc6b0605f59560ac8ef9d87c0283b8b5dc48"
        srcfiles=readzip(prev["SCMVSRC.ZIP"])
    elif base is None:
        root=HERE/"base"
        srcfiles={p.relative_to(root).as_posix():p.read_bytes() for p in root.rglob("*") if p.is_file()}
    else:srcfiles={k[5:]:v for k,v in prev.items() if k.startswith("base/")}
    for k,v in srcfiles.items():
        path=src/k;assert path.resolve().is_relative_to(src);path.parent.mkdir(parents=True,exist_ok=True);path.write_bytes(v)
    exe=build(src,out/"build",yasm)
    (out/"SCMVP13.ZIP").write_bytes(archive({"INSTALL.EXE":exe}))
    files={"base/"+k:v for k,v in srcfiles.items()}
    for k in ("pack.py","install.asm","keyboard.asm","BUILD.txt","COPYING"):files[k]=(HERE/k).read_bytes()
    (out/"SCMV13S.ZIP").write_bytes(archive(files))
    print("INSTALL.EXE",len(exe),hashlib.sha256(exe).hexdigest())
if __name__=="__main__":main()


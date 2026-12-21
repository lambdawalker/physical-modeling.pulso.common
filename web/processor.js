// SPDX-License-Identifier: MIT
import createEngine from './engine.js';
import descriptor from './config.js';
// AudioWorklet exposes audio time, but not every browser exposes performance.
globalThis.performance ??= {now:()=>currentTime*1000};
const scope = globalThis.webAudioModules.getModuleScope(descriptor.identifier);
class PulsoProcessor extends scope.WamProcessor {
    constructor(options) {
        super(options);
        const compiled = options.processorOptions.compiled;
        this.ready = Promise.resolve(createEngine({ instantiateWasm(imports, receive) {
            const instance = new WebAssembly.Instance(compiled, imports);
            receive(instance, compiled); return instance.exports;
        }})).then(engine => {
        this.engine=engine;
        if (!this.engine._pulso_init(sampleRate)) throw Error('Unsupported sample rate');
        this.left = this.engine._pulso_output(0) / 4;
        this.right = this.engine._pulso_output(1) / 4;
        });
    }
    async _onMessage(message) {
        try {
            await this.ready;
            if(message.data.pulsoRequest){
                const {id,kind,key,value,bytes}=message.data;
                let result;
                if(kind==='presentation'){
                    if(!this.presentation){
                        this.presentation={};const e=this.engine;
                        for(let i=0;i<e._pulso_count();i++){
                            const flags=e._pulso_flags(i);
                            // DPF kParameterIsHidden / kParameterIsOutput.
                            this.presentation[i]={hidden:!!(flags&0x40),readOnly:!!(flags&0x10),symbol:e.UTF8ToString(e._pulso_symbol(i))};
                        }
                    }
                    result=this.presentation;
                }else if(kind==='snapshot'){
                    const ptr=this.engine._pulso_snapshot()/4;
                    result=this.engine.HEAPF32.slice(ptr,ptr+this.engine._pulso_count());
                }else if(kind==='state'){
                    result=this.engine.ccall('pulso_state','number',['string','string'],[key,String(value)]);
                    if(!result)throw Error('Unsupported native editor action');
                }else if(kind==='impulse'){
                    if(!(bytes instanceof Uint8Array)||bytes.length>33554432)throw Error('Invalid WAV import');
                    this.engine.FS.writeFile('/pulso-ir.wav',bytes);
                    result=this.engine.ccall('pulso_state','number',['string','string'],['pulsoIR','/pulso-ir.wav']);
                }else throw Error('Unknown editor request');
                this.port.postMessage({pulsoReply:id,result});return;
            }
            await super._onMessage(message);
        }
        catch(error) { this.port.postMessage(message.data.pulsoRequest?{pulsoReply:message.data.id,error:error.message}:{pulsoError:error.message}); }
    }
    _generateWamParameterInfo() {
        const e = this.engine, info = {};
        for (let i=0; i<e._pulso_count(); i++) {
            if (e._pulso_flags(i) & 0x10 || e._pulso_min(i)>=e._pulso_max(i)) continue;
            const id=String(i);
            info[id]=new scope.WamParameterInfo(id, {
                label:e.UTF8ToString(e._pulso_name(i)), units:e.UTF8ToString(e._pulso_unit(i)),
                minValue:e._pulso_min(i), maxValue:e._pulso_max(i),
                defaultValue:e._pulso_get(i), discreteStep:(e._pulso_flags(i)&4)?1:0,
            });
        }
        return info;
    }
    // The C++ engine owns parameter smoothing. Apply automation at WAM's
    // scheduled sample boundary instead of duplicating interpolation in JS.
    _interpolateParameterValues() {}
    _setParameterValue(update) {
        if (!this._parameterInfo[update.id] || !Number.isFinite(update.value)) return;
        const p=this._parameterInfo[update.id];
        let value=update.normalized?p.denormalize(update.value):update.value;
        value=Math.min(p.maxValue,Math.max(p.minValue,value));
        if(p.discreteStep)value=Math.round(value);
        this.engine._pulso_set(Number(update.id),value);
        super._setParameterValue({id:update.id,value,normalized:false},false);
    }
    _getParameterValues(normalized, ids) {
        for(const id of ids?.length?ids:Object.keys(this._parameterState)) {
            if(this._parameterState[id])this._parameterState[id].value=this.engine._pulso_get(Number(id));
        }
        return super._getParameterValues(normalized,ids);
    }
    _getState() { return { ...super._getState(), schema:1, product:descriptor.identifier }; }
    _setState(state) {
        if(state?.schema!==1 || state.product!==descriptor.identifier) return;
        this._onMidi({bytes:[0xb0,120,0]});
        super._setState(state);
    }
    _onMidi({bytes}) {
        if(bytes?.length>=2)this.engine._pulso_midi(bytes[0],bytes[1],bytes[2]??0);
    }
    _onTransport(data) {
        this.transport={...data};
    }
    _onSysex() {} _onMpe() {} _onOsc() {}
    _process(start,end,inputs,outputs) {
        if(!outputs[0]?.length)return;
        const count=end-start;
        if(this.transport) {
            const t=this.transport,bpm=t.tempo??120;
            const barBeats=(t.timeSigNumerator??4)*4/(t.timeSigDenominator??4);
            const elapsed=t.playing?Math.max(0,currentTime+start/sampleRate-(t.currentBarStarted??currentTime)):0;
            const beat=(t.currentBar??0)*barBeats+elapsed*bpm/60;
            this.engine._pulso_transport(bpm,beat,t.playing?1:0);
        }
        this.engine._pulso_render(count);
        const heap=this.engine.HEAPF32;
        for(let i=0;i<count;i++) {
            outputs[0][0][start+i]=heap[this.left+i];
            if(outputs[0][1])outputs[0][1][start+i]=heap[this.right+i];
        }
    }
    destroy() { this.engine?._pulso_destroy();super.destroy(); }
}
registerProcessor(descriptor.identifier,PulsoProcessor);

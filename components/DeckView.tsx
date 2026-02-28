
import React, { useState, useEffect, useRef } from 'react';
import { Wizard, WizardType, SlotType } from '../types';
import { Sparkles, Shield, Move, Clock, Zap } from 'lucide-react';

interface DeckViewProps {
  wizards: Wizard[];
  onUpdateWizards: (wizards: Wizard[]) => void;
  onResume: () => void;
}

interface WizardIconProps {
  id: string;
  type: WizardType;
  isDragging?: boolean;
  onPointerDown: (e: React.PointerEvent, id: string) => void;
}

const WizardIcon: React.FC<WizardIconProps> = ({ id, type, isDragging, onPointerDown }) => (
  <div
    className={`p-1.5 md:p-2 rounded-full bg-indigo-500 border-2 border-indigo-300 shadow-md md:shadow-lg cursor-grab active:cursor-grabbing touch-none
      ${isDragging ? 'opacity-0' : 'opacity-100'} transition-opacity
    `}
    onPointerDown={(e) => onPointerDown(e, id)}
  >
    <Sparkles className="w-4 h-4 md:w-5 md:h-5 text-white animate-pulse" />
  </div>
);

const DeckView: React.FC<DeckViewProps> = ({ wizards, onUpdateWizards, onResume }) => {
  // Separate dragging ID (logic) from position (render) to avoid re-binding effects constantly
  const [draggingId, setDraggingId] = useState<string | null>(null);
  const [dragPos, setDragPos] = useState<{ x: number, y: number } | null>(null);

  // Refs to access latest state in event listeners without re-binding
  const wizardsRef = useRef(wizards);
  const onUpdateWizardsRef = useRef(onUpdateWizards);
  const draggingIdRef = useRef<string | null>(null);

  useEffect(() => { wizardsRef.current = wizards; }, [wizards]);
  useEffect(() => { onUpdateWizardsRef.current = onUpdateWizards; }, [onUpdateWizards]);

  // --- DRAG AND DROP HANDLERS ---
  const handlePointerDown = (e: React.PointerEvent, wizardId: string) => {
    e.preventDefault();
    e.stopPropagation();

    // Capture pointer to ensure events are tracked even if moving fast
    const target = e.currentTarget as HTMLElement;
    target.setPointerCapture(e.pointerId);

    // Initial position
    draggingIdRef.current = wizardId;
    setDraggingId(wizardId);
    setDragPos({ x: e.clientX, y: e.clientY });
  };

  useEffect(() => {
    // Only bind global listeners if we are currently dragging
    if (!draggingId) return;

    const handlePointerMove = (e: PointerEvent) => {
      e.preventDefault();
      setDragPos({ x: e.clientX, y: e.clientY });
    };

    const handlePointerUp = (e: PointerEvent) => {
      e.preventDefault();

      const currentId = draggingIdRef.current;
      if (!currentId) return;

      // Hit Test
      // Find element under cursor that is a slot
      const elements = document.elementsFromPoint(e.clientX, e.clientY);
      const slotElement = elements.find(el => el.hasAttribute('data-slot-type'));
      const inventoryElement = elements.find(el => el.hasAttribute('data-inventory'));

      const currentWizards = wizardsRef.current;
      const updateFn = onUpdateWizardsRef.current;
      let newSlot: SlotType | null | undefined = undefined;

      if (slotElement) {
        newSlot = slotElement.getAttribute('data-slot-type') as SlotType;
      } else if (inventoryElement) {
        newSlot = null;
      }

      if (newSlot !== undefined) {
        const newWizards = currentWizards.map(w => {
          if (w.id === currentId) {
            return { ...w, slot: newSlot as SlotType | null };
          }
          return w;
        });
        updateFn(newWizards);
      }

      // Cleanup
      setDraggingId(null);
      setDragPos(null);
      draggingIdRef.current = null;
    };

    window.addEventListener('pointermove', handlePointerMove);
    window.addEventListener('pointerup', handlePointerUp);
    window.addEventListener('pointercancel', handlePointerUp);

    return () => {
      window.removeEventListener('pointermove', handlePointerMove);
      window.removeEventListener('pointerup', handlePointerUp);
      window.removeEventListener('pointercancel', handlePointerUp);
    };
  }, [draggingId]); // Only runs on drag start/end

  // --- RENDERERS ---

  const Slot = ({ slot, label, icon, desc }: { slot: SlotType, label: string, icon: React.ReactNode, desc: string }) => {
    const slotWizards = wizards.filter(w => w.slot === slot);

    return (
      <div
        data-slot-type={slot}
        className={`relative flex flex-col items-center justify-between p-1.5 md:p-2 border-2 border-slate-500/50 bg-slate-900/60 backdrop-blur-md rounded-xl w-full h-full min-h-[80px] md:min-h-[100px] transition-colors
          hover:bg-slate-800/80 hover:border-indigo-400
        `}
      >
        <div className="absolute top-1.5 left-1.5 text-slate-400 opacity-50 scale-75 md:scale-100 origin-top-left">{icon}</div>
        <div className="mt-4 md:mt-6 flex flex-wrap justify-center gap-1 w-full flex-1 align-content-start">
          {slotWizards.map(w => (
            <WizardIcon
              key={w.id}
              id={w.id}
              type={w.type}
              isDragging={draggingId === w.id}
              onPointerDown={handlePointerDown}
            />
          ))}
          {slotWizards.length === 0 && <span className="text-[9px] md:text-[10px] text-slate-500 self-center">Empty</span>}
        </div>
        <div className="text-center w-full bg-slate-950/50 rounded p-1 mt-1">
          <p className="text-[10px] md:text-xs font-bold text-indigo-100">{label}</p>
          <p className="text-[8px] md:text-[10px] text-slate-400 leading-tight hidden sm:block">{desc}</p>
        </div>
      </div>
    );
  };

  const unassignedWizards = wizards.filter(w => w.slot === null);

  return (
    <div className="absolute inset-0 z-20 bg-black/30 backdrop-blur-sm flex flex-col p-2 select-none">

      {/* Title & Close */}
      <div className="flex justify-between items-center mb-1.5 px-2">
        <h1 className="text-lg md:text-xl font-bold text-white drop-shadow-md">DECK</h1>
        <button
          onClick={onResume}
          className="px-3 py-1.5 md:px-4 md:py-1 bg-blue-600 hover:bg-blue-500 text-white text-xs md:text-sm font-bold rounded shadow border-b-2 border-blue-800"
        >
          DONE
        </button>
      </div>

      {/* Grid Layout for Slots */}
      <div className="flex-1 grid grid-rows-3 gap-2 min-h-0">

        {/* Top Row */}
        <div className="grid grid-cols-2 gap-4">
          <Slot slot={SlotType.TIME} label="Time" icon={<Clock size={16} />} desc="Slow Motion" />
          <Slot slot={SlotType.LONG_RANGE} label="Long Range" icon={<Zap size={16} />} desc="Iceberg Spell" />
        </div>

        {/* Middle Row: Inventory */}
        <div
          data-inventory="true"
          className="relative bg-slate-800/40 border-2 border-dashed border-slate-600 rounded-xl flex flex-wrap items-center justify-center content-center gap-2 p-2 overflow-y-auto"
        >
          {unassignedWizards.length === 0 && (
            <p className="text-slate-500 text-xs text-center w-full">All wizards assigned!</p>
          )}
          {unassignedWizards.map(w => (
            <WizardIcon
              key={w.id}
              id={w.id}
              type={w.type}
              isDragging={draggingId === w.id}
              onPointerDown={handlePointerDown}
            />
          ))}
          <div className="absolute top-1 left-2 text-[10px] text-slate-500 uppercase tracking-widest">Crew Pool</div>
        </div>

        {/* Bottom Row */}
        <div className="grid grid-cols-2 gap-4">
          <Slot slot={SlotType.MOVEMENT} label="Movement" icon={<Move size={16} />} desc="Speed & Turn" />
          <Slot slot={SlotType.SHORT_RANGE} label="Short Range" icon={<Shield size={16} />} desc="Tornado Spell" />
        </div>
      </div>

      {/* Floating Drag Item */}
      {draggingId && dragPos && (
        <div
          className="fixed pointer-events-none z-50 p-2 rounded-full bg-indigo-500 border-2 border-indigo-300 shadow-2xl scale-125"
          style={{
            left: dragPos.x,
            top: dragPos.y,
            transform: 'translate(-50%, -50%)'
          }}
        >
          <Sparkles className="w-6 h-6 text-white" />
        </div>
      )}
    </div>
  );
};

export default DeckView;

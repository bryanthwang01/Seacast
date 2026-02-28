
import React, { useEffect, useRef, useState } from 'react';
import { Ship, Enemy, Projectile } from '../types';
import { GamePendingSpell } from '../App';
import { WORLD_WIDTH, WORLD_HEIGHT } from '../constants';

interface SeaViewProps {
  player: Ship;
  enemies: Enemy[];
  projectiles: Projectile[];
  pendingSpells?: GamePendingSpell[];
  onTap: (x: number, y: number) => void;
  onWindSteer: (input: { dx: number, dy: number } | null) => void;
  onSteer: (input: { type: 'TURN', dir: number } | { type: 'TARGET', angle: number } | null) => void;
  timeScale: number;
  hasWind: boolean;
}

const SeaView: React.FC<SeaViewProps> = ({ player, enemies, projectiles, pendingSpells = [], onTap, onWindSteer, onSteer, timeScale, hasWind }) => {
  const canvasRef = useRef<HTMLCanvasElement>(null);
  const joystickRef = useRef<{ id: number, startX: number, startY: number, currentX: number, currentY: number } | null>(null);
  const windJoystickRef = useRef<{ id: number, currentX: number, currentY: number } | null>(null);
  const touchStartRef = useRef<Map<number, { x: number, y: number, time: number }>>(new Map()); // Track multiple touches for spells
  const [screenSize, setScreenSize] = useState({ width: window.innerWidth, height: window.innerHeight });
  const enemyEchoesRef = useRef<Map<string, { x: number, y: number, rotation: number, type: string }[]>>(new Map());

  useEffect(() => {
    const handleResize = () => setScreenSize({ width: window.innerWidth, height: window.innerHeight });
    window.addEventListener('resize', handleResize);
    return () => window.removeEventListener('resize', handleResize);
  }, []);

  const getCameraZoom = () => {
    return screenSize.width < 768 ? 0.55 : (screenSize.width < 1024 ? 0.75 : 1.0);
  };

  const toWorld = (screenX: number, screenY: number) => {
    const cx = screenSize.width / 2, cy = screenSize.height / 2;
    const zoom = getCameraZoom();
    // Camera is now fixed (rotation 0)
    const dx = (screenX - cx) / zoom, dy = (screenY - cy) / zoom;
    return { x: player.x + dx, y: player.y + dy };
  };

  useEffect(() => {
    const canvas = canvasRef.current;
    if (!canvas) return;
    const ctx = canvas.getContext('2d');
    if (!ctx) return;

    let frameId: number;
    const render = () => {
      const { width: W, height: H } = screenSize;
      ctx.clearRect(0, 0, W, H);

      const camRot = 0; // Fixed camera
      const cx = W / 2, cy = H / 2;
      const zoom = getCameraZoom();
      const intensity = 1.0 - timeScale;

      ctx.save();
      ctx.translate(cx, cy);
      // ctx.rotate(camRot); // Removed rotation
      ctx.scale(zoom, zoom);
      ctx.translate(-player.x, -player.y);

      // --- WORLD START ---
      if (timeScale < 1.0) {
        const desat = 100 * (1.0 - Math.pow(intensity, 0.4));
        ctx.filter = `saturate(${desat}%) brightness(${80 + 20 * timeScale}%)`;
      }

      ctx.fillStyle = '#ffffff';
      ctx.fillRect(-500, -500, WORLD_WIDTH + 1000, WORLD_HEIGHT + 1000);

      // Warping Grid Logic
      const wobble = timeScale < 0.2 ? Math.sin(performance.now() / 400) * 10 * intensity : 0;
      ctx.strokeStyle = '#f1f5f9';
      ctx.lineWidth = 2;
      const gs = 100;
      ctx.beginPath();
      for (let x = 0; x <= WORLD_WIDTH; x += gs) {
        ctx.moveTo(x + wobble, 0); ctx.lineTo(x - wobble, WORLD_HEIGHT);
      }
      for (let y = 0; y <= WORLD_HEIGHT; y += gs) {
        ctx.moveTo(0, y + wobble); ctx.lineTo(WORLD_WIDTH, y - wobble);
      }
      ctx.stroke();

      ctx.strokeStyle = '#f87171';
      ctx.lineWidth = 10;
      ctx.strokeRect(0, 0, WORLD_WIDTH, WORLD_HEIGHT);

      // Pending Spells
      pendingSpells.forEach(p => {
        const prg = Math.min(1, p.progress);
        ctx.save();
        ctx.translate(p.x, p.y);
        ctx.strokeStyle = 'rgba(0, 0, 0, 0.1)';
        ctx.lineWidth = 6;
        ctx.beginPath(); ctx.arc(0, 0, 40, 0, Math.PI * 2); ctx.stroke();
        ctx.strokeStyle = '#06b6d4';
        ctx.setLineDash([10, 5]);
        ctx.beginPath(); ctx.arc(0, 0, 40, -Math.PI / 2, (-Math.PI / 2) + (Math.PI * 2 * prg)); ctx.stroke();
        ctx.restore();
      });

      // Projectiles
      projectiles.forEach(p => {
        ctx.save();
        ctx.translate(p.x, p.y);
        ctx.rotate(p.rotation + Math.PI / 2);
        if (p.type === 'CANNONBALL') {
          ctx.fillStyle = '#1e293b';
          ctx.beginPath(); ctx.arc(0, 0, p.radius, 0, Math.PI * 2); ctx.fill();
        } else if (p.type === 'TORNADO') {
          const t = performance.now() / 150;
          ctx.strokeStyle = '#94a3b8';
          ctx.lineWidth = 5;
          ctx.beginPath();
          ctx.ellipse(0, -20, 10, 5, t, 0, Math.PI * 2);
          ctx.ellipse(0, 0, 20, 8, -t, 0, Math.PI * 2);
          ctx.ellipse(0, 25, 30, 12, t, 0, Math.PI * 2);
          ctx.stroke();
        } else if (p.type === 'ICEBERG') {
          ctx.fillStyle = '#bae6fd'; ctx.strokeStyle = '#0ea5e9'; ctx.lineWidth = 6;
          ctx.beginPath();
          for (let i = 0; i < 8; i++) {
            const a = (i / 8) * Math.PI * 2;
            const r = p.radius + (Math.sin(performance.now() / 500 + i) * 2);
            const px = Math.cos(a) * r, py = Math.sin(a) * r;
            if (i === 0) ctx.moveTo(px, py); else ctx.lineTo(px, py);
          }
          ctx.closePath(); ctx.fill(); ctx.stroke();
        }
        ctx.restore();
      });

      // Enemies
      enemies.forEach(e => {
        let echoes = enemyEchoesRef.current.get(e.id) || [];
        if (timeScale < 0.5 && e.type === 'CHASER') {
          echoes.unshift({ x: e.x, y: e.y, rotation: e.rotation, type: e.type });
          if (echoes.length > 12) echoes.pop();
          enemyEchoesRef.current.set(e.id, echoes);
          echoes.forEach((echo, i) => {
            ctx.save(); ctx.translate(echo.x, echo.y); ctx.rotate(echo.rotation + Math.PI / 2);
            ctx.globalAlpha = (0.5 * (1 - i / echoes.length)) * intensity;
            ctx.fillStyle = echo.type === 'SHOOTER' ? '#9333ea' : '#b91c1c';
            ctx.beginPath();
            if (echo.type === 'SHOOTER') {
              ctx.moveTo(0, -18); ctx.lineTo(15, 15); ctx.lineTo(-15, 15);
            } else {
              ctx.arc(0, 0, 18, 0, Math.PI * 2);
            }
            ctx.fill();
            ctx.restore();
          });
        } else { enemyEchoesRef.current.delete(e.id); }

        ctx.save();
        ctx.translate(e.x, e.y);
        ctx.rotate(e.rotation + Math.PI / 2);
        ctx.globalAlpha = 1.0;

        ctx.beginPath();
        if (e.type === 'SHOOTER') {
          // Shooter: Purple galleon shape
          ctx.fillStyle = '#9333ea';
          ctx.moveTo(0, -e.radius - 5);
          ctx.lineTo(e.radius, e.radius);
          ctx.lineTo(-e.radius, e.radius);
          ctx.closePath();
          ctx.fill();
          // little cannon on front
          ctx.fillStyle = '#1e293b';
          ctx.fillRect(-2, -e.radius - 12, 4, 10);
        } else {
          // Chaser: Spiky red ball (Kamikaze)
          ctx.fillStyle = '#b91c1c';
          ctx.arc(0, 0, e.radius, 0, Math.PI * 2);
          ctx.fill();
          ctx.fillStyle = '#f59e0b';
          for (let i = 0; i < 8; i++) {
            ctx.beginPath();
            ctx.moveTo(Math.cos(i * Math.PI / 4) * (e.radius - 2), Math.sin(i * Math.PI / 4) * (e.radius - 2));
            ctx.lineTo(Math.cos(i * Math.PI / 4) * (e.radius + 6), Math.sin(i * Math.PI / 4) * (e.radius + 6));
            ctx.lineTo(Math.cos((i + 0.5) * Math.PI / 4) * (e.radius - 2), Math.sin((i + 0.5) * Math.PI / 4) * (e.radius - 2));
            ctx.fill();
          }
        }
        ctx.fillStyle = '#fee2e2'; ctx.fillRect(-15, -35, 30, 5);
        ctx.fillStyle = '#ef4444'; ctx.fillRect(-15, -35, 30 * (e.hp / e.maxHp), 5);
        ctx.restore();
      });

      ctx.filter = 'none';

      // Player
      ctx.save();
      ctx.translate(player.x, player.y);
      ctx.rotate(player.rotation + Math.PI / 2);
      ctx.fillStyle = player.invulnerableTime > 0 ? '#fbbf24' : '#2563eb';
      ctx.shadowColor = 'rgba(0,0,0,0.5)'; ctx.shadowBlur = 30;
      ctx.beginPath();
      // Ship dimensions scaled down slightly
      ctx.moveTo(0, -70);
      ctx.quadraticCurveTo(25, -25, 25, 40);
      ctx.quadraticCurveTo(0, 25, -25, 40);
      ctx.quadraticCurveTo(-25, -25, 0, -70);
      ctx.fill();
      // Deck details
      ctx.fillStyle = '#f8fafc';
      ctx.fillRect(-15, -15, 30, 40);
      ctx.restore();

      ctx.restore();

      // Joystick Rendering
      if (joystickRef.current) {
        const { startX, startY, currentX, currentY } = joystickRef.current;
        const dx = currentX - startX;
        const dy = currentY - startY;
        const dist = Math.min(45, Math.sqrt(dx * dx + dy * dy));
        const angle = Math.atan2(dy, dx);

        const stickX = startX + Math.cos(angle) * dist;
        const stickY = startY + Math.sin(angle) * dist;

        ctx.save();
        ctx.strokeStyle = 'rgba(128, 128, 128, 0.5)';
        ctx.lineWidth = 2;
        ctx.beginPath();
        ctx.arc(startX, startY, 45, 0, Math.PI * 2);
        ctx.stroke();

        ctx.fillStyle = 'rgba(128, 128, 128, 0.8)';
        ctx.beginPath();
        ctx.arc(stickX, stickY, 15, 0, Math.PI * 2);
        ctx.fill();
        ctx.restore();
      }

      // Wind Joystick Rendering
      if (hasWind) {
        const rightJoyX = screenSize.width - 80;
        const rightJoyY = screenSize.height - 80;

        ctx.save();
        ctx.strokeStyle = 'rgba(128, 128, 128, 0.5)';
        ctx.lineWidth = 2;
        ctx.beginPath();
        ctx.arc(rightJoyX, rightJoyY, 45, 0, Math.PI * 2);
        ctx.stroke();

        let windKnobX = rightJoyX;
        let windKnobY = rightJoyY;

        if (windJoystickRef.current) {
          const dx = windJoystickRef.current.currentX - rightJoyX;
          const dy = windJoystickRef.current.currentY - rightJoyY;
          const dist = Math.min(45, Math.hypot(dx, dy));
          const angle = Math.atan2(dy, dx);
          windKnobX = rightJoyX + Math.cos(angle) * dist;
          windKnobY = rightJoyY + Math.sin(angle) * dist;
        }

        ctx.fillStyle = 'rgba(128, 128, 128, 0.8)';
        ctx.beginPath();
        ctx.arc(windKnobX, windKnobY, 15, 0, Math.PI * 2);
        ctx.fill();
        ctx.restore();
      }

      // Screen Effects
      if (timeScale < 1.0) {
        const pulse = Math.sin(performance.now() / 300) * 0.1 + 0.9;
        const g = ctx.createRadialGradient(cx, cy, W * 0.15, cx, cy, W * 0.85);
        g.addColorStop(0, 'rgba(0, 0, 0, 0)');
        g.addColorStop(0.7, `rgba(99, 102, 241, ${0.1 * intensity})`);
        g.addColorStop(1.0, `rgba(6, 182, 212, ${0.5 * intensity * pulse})`);
        ctx.fillStyle = g;
        ctx.fillRect(0, 0, W, H);

        if (timeScale < 0.1) {
          ctx.globalAlpha = 0.05;
          for (let i = 0; i < 60; i++) {
            ctx.fillStyle = Math.random() > 0.5 ? '#fff' : '#4df';
            ctx.fillRect(Math.random() * W, Math.random() * H, 2, 2);
          }
          ctx.globalAlpha = 1.0;
        }
      }

      frameId = requestAnimationFrame(render);
    };

    frameId = requestAnimationFrame(render);
    return () => cancelAnimationFrame(frameId);
  }, [player, enemies, projectiles, pendingSpells, screenSize, timeScale, hasWind]);

  const handlePointerDown = (e: React.PointerEvent) => {
    // Prevent default to avoid scrolling/selection if possible (though CSS touch-action: none is better)

    // Restricted joystick area: Left 33%, Bottom 50%.
    // This keeps it suitably narrow but vertically longer for ease of reach.
    const isJoystickArea = e.clientX < (screenSize.width / 3) && e.clientY > (screenSize.height / 2);

    const rightJoyX = screenSize.width - 80;
    const rightJoyY = screenSize.height - 80;
    const isWindJoystickArea = Math.hypot(e.clientX - rightJoyX, e.clientY - rightJoyY) < 70;

    if (isJoystickArea) {
      if (!joystickRef.current) {
        joystickRef.current = {
          id: e.pointerId,
          startX: e.clientX, startY: e.clientY,
          currentX: e.clientX, currentY: e.clientY
        };
      }
    } else if (hasWind && isWindJoystickArea) {
      if (!windJoystickRef.current) {
        windJoystickRef.current = {
          id: e.pointerId,
          currentX: e.clientX, currentY: e.clientY
        };
      }
    } else {
      // Everywhere else -> Spells
      touchStartRef.current.set(e.pointerId, { x: e.clientX, y: e.clientY, time: performance.now() });
    }
  };

  const handlePointerMove = (e: React.PointerEvent) => {
    if (joystickRef.current && joystickRef.current.id === e.pointerId) {
      joystickRef.current.currentX = e.clientX;
      joystickRef.current.currentY = e.clientY;

      const dx = e.clientX - joystickRef.current.startX;
      const dy = e.clientY - joystickRef.current.startY;
      if (Math.hypot(dx, dy) > 10) { // Deadzone
        const angle = Math.atan2(dy, dx);
        onSteer({ type: 'TARGET', angle });
      }
    }

    if (windJoystickRef.current && windJoystickRef.current.id === e.pointerId) {
      windJoystickRef.current.currentX = e.clientX;
      windJoystickRef.current.currentY = e.clientY;

      const dx = e.clientX - (screenSize.width - 80);
      const dy = e.clientY - (screenSize.height - 80);
      if (Math.hypot(dx, dy) > 10) {
        onWindSteer({ dx, dy });
      } else {
        onWindSteer(null);
      }
    }
  };

  const handlePointerUp = (e: React.PointerEvent) => {
    if (joystickRef.current && joystickRef.current.id === e.pointerId) {
      joystickRef.current = null;
      onSteer(null);
    }

    if (windJoystickRef.current && windJoystickRef.current.id === e.pointerId) {
      windJoystickRef.current = null;
      onWindSteer(null);
    }

    if (touchStartRef.current.has(e.pointerId)) {
      const start = touchStartRef.current.get(e.pointerId)!;
      touchStartRef.current.delete(e.pointerId);

      const dx = e.clientX - start.x;
      const dy = e.clientY - start.y;
      const dt = performance.now() - start.time;
      const dist = Math.hypot(dx, dy);

      if (dist < 20 && dt < 350) {
        // Taps on the SeaView screen are now ignored. Icebergs must be dragged from the UI orb.
      }
    }
  };

  const handlePointerCancel = (e: React.PointerEvent) => {
    handlePointerUp(e);
  };

  return (
    <div className="relative w-full h-full overflow-hidden no-select touch-none"
      onPointerDown={handlePointerDown}
      onPointerMove={handlePointerMove}
      onPointerUp={handlePointerUp}
      onPointerCancel={handlePointerCancel}
      onPointerLeave={handlePointerCancel}
    >
      <canvas ref={canvasRef} width={screenSize.width} height={screenSize.height} className="block" />
    </div>
  );
};

export default SeaView;

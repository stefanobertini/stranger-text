const canvas = document.getElementById('ashCanvas');
const ctx = canvas.getContext('2d');

let particles = [];
const particleCount = 40; // <--- MODIFICA QUI IL NUMERO DI PARTICELLE

function resize() {
    canvas.width = window.innerWidth;
    canvas.height = window.innerHeight;
}

window.addEventListener('resize', resize);
resize();

class Particle {
    constructor() {
        this.init();
    }

    init() {
        this.x = Math.random() * canvas.width;
        this.y = Math.random() * canvas.height;
        // DIMENSIONE: raggio casuale tra 0.5 e 2.5 pixel
        this.size = Math.random() * 2 + 0.5;
        this.speedX = (Math.random() - 0.5) * 0.5; // Leggera deriva orizzontale
        this.speedY = -(Math.random() * 0.8 + 0.2); // Velocità verso l'alto
        this.opacity = Math.random() * 0.5 + 0.1;
        this.wobble = Math.random() * 0.02; // Oscillazione individuale
        this.wobbleSpeed = Math.random() * 0.05;
    }

    update() {
        this.y += this.speedY;
        this.x += this.speedX + Math.sin(Date.now() * this.wobble) * 0.2;

        // Se esce dallo schermo, ricompare dal basso
        if (this.y < -10) {
            this.y = canvas.height + 10;
            this.x = Math.random() * canvas.width;
        }
    }

    draw() {
        ctx.fillStyle = `rgba(255, 255, 255, ${this.opacity})`;
        ctx.beginPath();
        ctx.arc(this.x, this.y, this.size, 0, Math.PI * 2);
        ctx.fill();
    }
}

function createParticles() {
    for (let i = 0; i < particleCount; i++) {
        particles.push(new Particle());
    }
}

function animate() {
    ctx.clearRect(0, 0, canvas.width, canvas.height);
    particles.forEach(p => {
        p.update();
        p.draw();
    });
    requestAnimationFrame(animate);
}

createParticles();
animate();

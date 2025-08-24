
var Square = Square || function(size, init_pos, vel) {
  this.size = size || 50;
  this.pos = init_pos || new Vec2(0, 0);
  this.vel = vel || new Vec2(VELOCITY, VELOCITY);
  this.color = RGB(Math.random()*255, Math.random()*255, Math.random()*255, 150);
  this.dir = new Vec2(1, 1);
}
Square.prototype.draw = function() {
  fill_rect(this.pos.x, this.pos.y, this.size, this.size, this.color);
  outline_rect(this.pos.x, this.pos.y, this.size, this.size, RGB(255, 255, 255, 255));
};
Square.prototype.update = function(dt) {
  var screen = screen_size();
  this.pos.x += this.dir.x * this.vel.x * dt;
  if ((this.pos.x + this.size >= screen.x && this.dir.x > 0) || (this.pos.x < 0 && this.dir.x < 0)) {
    this.dir.x *= -1;
    this.pos.x = Math.clamp(this.pos.x, 0, screen.x);
  }

  this.pos.y += this.dir.y * this.vel.y * dt;
  if ((this.pos.y + this.size >= screen.y && this.dir.y > 0) || (this.pos.y < 0 && this.dir.y < 0)) {
    this.dir.y *= -1;
    this.pos.y = Math.clamp(this.pos.y, 0, screen.y);
  }
}

var state = state || { squares: [], };

function init() {
  var width = 800;
  var height = width/16*9;
  
  for (var i = 0; i < 100; ++i) {
    var vel_x = 100+Math.floor(Math.random()*101);
    var vel_y = 100+Math.floor(Math.random()*101);
    var entity = new Square(50, new Vec2(width / 2, height / 2), new Vec2(vel_x, vel_y));
    entity.dir.x = Math.round(Math.random()) == 0 ? -1 : 1;
    entity.dir.y = Math.round(Math.random()) == 0 ? -1 : 1;
    state.squares.push(entity);
  }
  
  return {
    title: "Hello, World!",
    width: width,
    height: height,
  };
}

function draw() {
  clear_background(RGB(18));
  // var screen = screen_size();
  // fill_rect(0, 0, screen.x, screen.y, RGB(18, 18, 18, 150));

  for (var i = 0; i < state.squares.length; ++i) {
    state.squares[i].draw();
  }
}


function update(dt) {
  for (var i = 0; i < state.squares.length; ++i) {
    state.squares[i].update(dt);
  }
}


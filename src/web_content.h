#ifndef WEB_CONTENT_H
#define WEB_CONTENT_H

class WebContent {
public:
  String getFullHTML();
  
private:
  String getHTMLStructure();
  String getCSS();
  String getJavaScript();
};

String WebContent::getFullHTML() {
  String html = "<!DOCTYPE html><html lang=\"en\"><head>";
  html += "<meta charset=\"UTF-8\">";
  html += "<meta name=\"viewport\" content=\"width=device-width, initial-scale=1.0\">";
  html += "<title>MatrixPortal TODO</title>";
  html += "<style>" + getCSS() + "</style>";
  html += "</head><body>";
  html += getHTMLStructure();
  html += "<script>" + getJavaScript() + "</script>";
  html += "</body></html>";
  return html;
}

String WebContent::getHTMLStructure() {
  String html = "";
  html += "<div class=\"container\">";
  html += "<h1>MatrixPortal TODO</h1>";
  
  // Stats bar
  html += "<div id=\"stats\" class=\"stats\"></div>";
  
  // Add TODO form
  html += "<div class=\"add-form\">";
  html += "<input type=\"text\" id=\"newTodo\" placeholder=\"Add new TODO...\" maxlength=\"50\" onkeypress=\"if(event.key==='Enter')addTodo()\" oninput=\"validateAndWarn(this)\">";
  html += "<button onclick=\"addTodo()\">Add</button>";
  html += "</div>";
  
  // TODO list container
  html += "<div id=\"todos\" class=\"todos\"></div>";
  
  html += "</div>";
  return html;
}

String WebContent::getCSS() {
  String css = "";
  
  // Base styles
  css += "* { margin: 0; padding: 0; box-sizing: border-box; }";
  css += "body {";
  css += "  font-family: -apple-system, BlinkMacSystemFont, 'Segoe UI', Roboto, sans-serif;";
  css += "  background: linear-gradient(135deg, #667eea 0%, #764ba2 100%);";
  css += "  min-height: 100vh;";
  css += "  padding: 20px;";
  css += "}";
  
  // Container
  css += ".container {";
  css += "  max-width: 800px;";
  css += "  margin: 0 auto;";
  css += "  background: white;";
  css += "  border-radius: 20px;";
  css += "  padding: 30px;";
  css += "  box-shadow: 0 20px 60px rgba(0,0,0,0.3);";
  css += "}";
  
  // Header
  css += "h1 {";
  css += "  color: #333;";
  css += "  margin-bottom: 30px;";
  css += "  text-align: center;";
  css += "  font-size: 2.5em;";
  css += "  background: linear-gradient(135deg, #667eea, #764ba2);";
  css += "  -webkit-background-clip: text;";
  css += "  -webkit-text-fill-color: transparent;";
  css += "}";
  
  // Stats
  css += ".stats {";
  css += "  display: flex;";
  css += "  justify-content: space-around;";
  css += "  margin-bottom: 30px;";
  css += "  padding: 20px;";
  css += "  background: #f8f9fa;";
  css += "  border-radius: 10px;";
  css += "}";
  
  css += ".stat {";
  css += "  text-align: center;";
  css += "}";
  
  css += ".stat-value {";
  css += "  font-size: 2em;";
  css += "  font-weight: bold;";
  css += "  color: #667eea;";
  css += "}";
  
  css += ".stat-label {";
  css += "  color: #666;";
  css += "  font-size: 0.9em;";
  css += "  margin-top: 5px;";
  css += "}";
  
  // Add form
  css += ".add-form {";
  css += "  display: flex;";
  css += "  gap: 10px;";
  css += "  margin-bottom: 20px;";
  css += "}";
  
  css += ".add-form input {";
  css += "  flex: 1;";
  css += "  padding: 12px 15px;";
  css += "  border: 2px solid #e0e0e0;";
  css += "  border-radius: 8px;";
  css += "  font-size: 16px;";
  css += "  transition: border-color 0.3s;";
  css += "}";
  
  css += ".add-form input:focus {";
  css += "  outline: none;";
  css += "  border-color: #667eea;";
  css += "}";
  
  css += ".add-form button {";
  css += "  padding: 12px 30px;";
  css += "  background: linear-gradient(135deg, #667eea, #764ba2);";
  css += "  color: white;";
  css += "  border: none;";
  css += "  border-radius: 8px;";
  css += "  font-size: 16px;";
  css += "  cursor: pointer;";
  css += "  transition: transform 0.2s;";
  css += "}";
  
  css += ".add-form button:hover {";
  css += "  transform: translateY(-2px);";
  css += "}";
  
  // TODO items
  css += ".todo {";
  css += "  margin: 10px 0;";
  css += "  padding: 15px;";
  css += "  background: white;";
  css += "  border: 2px solid #e0e0e0;";
  css += "  border-radius: 10px;";
  css += "  display: flex;";
  css += "  align-items: center;";
  css += "  gap: 10px;";
  css += "  transition: all 0.3s;";
  css += "  cursor: move;";
  css += "}";
  
  css += ".todo:hover {";
  css += "  border-color: #667eea;";
  css += "  box-shadow: 0 5px 15px rgba(102, 126, 234, 0.2);";
  css += "}";
  
  css += ".todo.dragging {";
  css += "  opacity: 0.5;";
  css += "}";
  
  css += ".todo.drag-over {";
  css += "  border-top: 3px solid #667eea;";
  css += "}";
  
  css += ".todo.done .todo-text {";
  css += "  text-decoration: line-through;";
  css += "  color: #999;";
  css += "}";
  
  css += ".position {";
  css += "  background: #667eea;";
  css += "  color: white;";
  css += "  padding: 5px 10px;";
  css += "  border-radius: 5px;";
  css += "  font-weight: bold;";
  css += "  font-size: 0.9em;";
  css += "}";
  
  css += ".todo-text {";
  css += "  flex: 1;";
  css += "  cursor: text;";
  css += "  padding: 5px;";
  css += "}";
  
  css += ".todo-edit {";
  css += "  flex: 1;";
  css += "  padding: 5px;";
  css += "  border: 1px solid #667eea;";
  css += "  border-radius: 5px;";
  css += "  font-size: inherit;";
  css += "  font-family: inherit;";
  css += "}";
  
  css += "button {";
  css += "  padding: 8px 15px;";
  css += "  border: none;";
  css += "  border-radius: 5px;";
  css += "  cursor: pointer;";
  css += "  font-size: 14px;";
  css += "  transition: all 0.2s;";
  css += "}";
  
  css += "button:hover {";
  css += "  transform: translateY(-1px);";
  css += "}";
  
  css += ".todo button:first-of-type {";
  css += "  background: #4CAF50;";
  css += "  color: white;";
  css += "}";
  
  css += ".todo button.delete {";
  css += "  background: #f44336;";
  css += "  color: white;";
  css += "}";
  
  return css;
}

String WebContent::getJavaScript() {
  String js = "";
  
  // Global variables
  js += "let editingId = null;";
  js += "let draggedItem = null;";
  
  // Character validation - only ASCII 32-126 allowed
  js += "function sanitizeInput(text) {";
  js += "  return text.replace(/[^\\x20-\\x7E]/g, '');";
  js += "}";
  
  js += "function validateAndWarn(input) {";
  js += "  const original = input.value;";
  js += "  const sanitized = sanitizeInput(original);";
  js += "  if (original !== sanitized) {";
  js += "    input.value = sanitized;";
  js += "    alert('Invalid characters removed. Only ASCII characters are supported.');";
  js += "  }";
  js += "  if (input.value.length > 50) {";
  js += "    input.value = input.value.substring(0, 50);";
  js += "  }";
  js += "}";
  
  // Load statistics
  js += "function loadStats() {";
  js += "  fetch('/api/stats').then(r => r.json()).then(data => {";
  js += "    let html = '';";
  js += "    html += '<div class=\"stat\">';";
  js += "    html += '<div class=\"stat-value\">' + data.active + '</div>';";
  js += "    html += '<div class=\"stat-label\">Active</div>';";
  js += "    html += '</div>';";
  js += "    html += '<div class=\"stat\">';";
  js += "    html += '<div class=\"stat-value\">' + data.done + '</div>';";
  js += "    html += '<div class=\"stat-label\">Completed</div>';";
  js += "    html += '</div>';";
  js += "    html += '<div class=\"stat\">';";
  js += "    html += '<div class=\"stat-value\">' + data.total + '</div>';";
  js += "    html += '<div class=\"stat-label\">Total</div>';";
  js += "    html += '</div>';";
  js += "    html += '<div class=\"stat\">';";
  js += "    html += '<div class=\"stat-value\">' + (data.freeMemory/1000).toFixed(1) + 'k</div>';";
  js += "    html += '<div class=\"stat-label\">Free RAM</div>';";
  js += "    html += '</div>';";
  js += "    document.getElementById('stats').innerHTML = html;";
  js += "  });";
  js += "}";
  
  // Load TODOs
  js += "function loadTodos() {";
  js += "  fetch('/api/todos').then(r => r.json()).then(data => {";
  js += "    let html = '';";
  js += "    data.todos.forEach(todo => {";
  js += "      html += '<div class=\"todo ' + (todo.done ? 'done' : '') + '\" ';";
  js += "      html += 'id=\"todo-' + todo.id + '\" ';";
  js += "      html += 'draggable=\"true\" ';";
  js += "      html += 'data-id=\"' + todo.id + '\" ';";
  js += "      html += 'data-position=\"' + todo.position + '\">';";
  js += "      html += '<span class=\"position\">#' + (todo.position + 1) + '</span>';";
  js += "      html += '<span class=\"todo-text\" ';";
  js += "      html += 'onclick=\"startEdit(' + todo.id + ', this)\" ';";
  js += "      html += 'data-text=\"' + todo.text.replace(/\"/g, '&quot;') + '\">';";
  js += "      html += todo.text + '</span>';";
  js += "      html += '<button onclick=\"event.stopPropagation(); toggleTodo(' + todo.id + ')\">';";
  js += "      html += 'Toggle</button>';";
  js += "      html += '<button class=\"delete\" onclick=\"event.stopPropagation(); deleteTodo(' + todo.id + ')\">';";
  js += "      html += 'Delete</button>';";
  js += "      html += '</div>';";
  js += "    });";
  js += "    document.getElementById('todos').innerHTML = html;";
  js += "    initDragAndDrop();";
  js += "    loadStats();";
  js += "  });";
  js += "}";
  
  // Add TODO
  js += "function addTodo() {";
  js += "  const input = document.getElementById('newTodo');";
  js += "  validateAndWarn(input);";
  js += "  const text = sanitizeInput(input.value.trim());";
  js += "  if (!text) return;";
  js += "  fetch('/api/todos', {";
  js += "    method: 'POST',";
  js += "    headers: { 'Content-Type': 'application/json' },";
  js += "    body: JSON.stringify({ text: text })";
  js += "  }).then(r => r.json()).then(data => {";
  js += "    if (data.success || data.id) {";
  js += "      input.value = '';";
  js += "      loadTodos();";
  js += "    }";
  js += "  });";
  js += "}";
  
  // Toggle TODO
  js += "function toggleTodo(id) {";
  js += "  fetch('/api/todos/' + id + '/toggle', { method: 'PUT' })";
  js += "    .then(() => loadTodos());";
  js += "}";
  
  // Delete TODO
  js += "function deleteTodo(id) {";
  js += "  if (!confirm('Delete this TODO?')) return;";
  js += "  fetch('/api/todos/' + id, { method: 'DELETE' })";
  js += "    .then(() => loadTodos());";
  js += "}";
  
  // Edit functions
  js += "function startEdit(id, elem) {";
  js += "  if (editingId !== null) return;";
  js += "  editingId = id;";
  js += "  const text = elem.getAttribute('data-text');";
  js += "  const input = document.createElement('input');";
  js += "  input.className = 'todo-edit';";
  js += "  input.value = text;";
  js += "  input.addEventListener('keydown', function(event) { handleEditKey(event, id); });";
  js += "  input.addEventListener('blur', function() { saveEdit(id); });";
  js += "  elem.innerHTML = '';";
  js += "  elem.appendChild(input);";
  js += "  input.focus();";
  js += "  input.select();";
  js += "}";
  
  js += "function handleEditKey(event, id) {";
  js += "  if (event.key === 'Enter') {";
  js += "    event.preventDefault();";
  js += "    saveEdit(id);";
  js += "  } else if (event.key === 'Escape') {";
  js += "    cancelEdit(id);";
  js += "  }";
  js += "}";
  
  js += "function saveEdit(id) {";
  js += "  const input = document.querySelector('#todo-' + id + ' .todo-edit');";
  js += "  if (!input) return;";
  js += "  validateAndWarn(input);";
  js += "  const newText = sanitizeInput(input.value.trim());";
  js += "  if (newText) {";
  js += "    fetch('/api/todos/' + id, {";
  js += "      method: 'PUT',";
  js += "      headers: { 'Content-Type': 'application/json' },";
  js += "      body: JSON.stringify({ text: newText })";
  js += "    }).then(() => {";
  js += "      editingId = null;";
  js += "      loadTodos();";
  js += "    });";
  js += "  } else {";
  js += "    cancelEdit(id);";
  js += "  }";
  js += "}";
  
  js += "function cancelEdit(id) {";
  js += "  editingId = null;";
  js += "  loadTodos();";
  js += "}";
  
  // Drag and drop
  js += "function initDragAndDrop() {";
  js += "  document.querySelectorAll('.todo').forEach(todo => {";
  js += "    todo.addEventListener('dragstart', handleDragStart);";
  js += "    todo.addEventListener('dragover', handleDragOver);";
  js += "    todo.addEventListener('drop', handleDrop);";
  js += "    todo.addEventListener('dragend', handleDragEnd);";
  js += "    todo.addEventListener('dragenter', handleDragEnter);";
  js += "    todo.addEventListener('dragleave', handleDragLeave);";
  js += "  });";
  js += "}";
  
  js += "function handleDragStart(e) {";
  js += "  draggedItem = this;";
  js += "  this.classList.add('dragging');";
  js += "  e.dataTransfer.effectAllowed = 'move';";
  js += "  e.dataTransfer.setData('text/html', this.innerHTML);";
  js += "}";
  
  js += "function handleDragOver(e) {";
  js += "  if (e.preventDefault) e.preventDefault();";
  js += "  e.dataTransfer.dropEffect = 'move';";
  js += "  return false;";
  js += "}";
  
  js += "function handleDragEnter(e) {";
  js += "  if (this !== draggedItem) {";
  js += "    this.classList.add('drag-over');";
  js += "  }";
  js += "}";
  
  js += "function handleDragLeave(e) {";
  js += "  this.classList.remove('drag-over');";
  js += "}";
  
  js += "function handleDrop(e) {";
  js += "  if (e.stopPropagation) e.stopPropagation();";
  js += "  if (draggedItem !== this) {";
  js += "    const draggedId = draggedItem.getAttribute('data-id');";
  js += "    const targetPosition = parseInt(this.getAttribute('data-position'));";
  js += "    fetch('/api/todos/' + draggedId + '/position', {";
  js += "      method: 'PUT',";
  js += "      headers: { 'Content-Type': 'application/json' },";
  js += "      body: JSON.stringify({ position: targetPosition })";
  js += "    }).then(() => loadTodos());";
  js += "  }";
  js += "  return false;";
  js += "}";
  
  js += "function handleDragEnd(e) {";
  js += "  document.querySelectorAll('.todo').forEach(todo => {";
  js += "    todo.classList.remove('dragging', 'drag-over');";
  js += "  });";
  js += "  draggedItem = null;";
  js += "}";
  
  // Initialize on load
  js += "window.addEventListener('load', loadTodos);";
  
  return js;
}

#endif
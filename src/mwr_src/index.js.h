/*
 *  index.js.h
 *
 *  Created on: 19.12.2026
 *  Updated on: 19.12.2026
 *      Author: Vijay Hibbare
 * email : vijay_hibbare@yahoo.co.in
 *
 */
#ifndef INDEX_JS_H_
#define INDEX_JS_H_

#include "Arduino.h"

// file in raw data format for PROGMEM
//

const char index_js[] PROGMEM = R"=====(

/*****************************************************************************************************************************************************
 *                                              c o m m o n   J S T r e e                                                                            *
 ****************************************************************************************************************************************************/


var iconFolderYellow = "data:image/png;base64,iVBORw0KGgoAAAANSUhEUgAAABgAAAAYCAYAAADgdz34AAAABHNCSVQICAgIfAhkiAAAAL9J"
                + "REFUSIntlL0KwmAMRU9qFaydHHXS53L3NfoyLr6Ui+ImCKUotr0ulg4t2l9Q6Z3CB19ObkgC3y5J42YfwaTA6bieD1DJ2i"
                + "fZM5IoJCp7AwiC3KUCCo4N4LTzVAW+CKOJbXlUL5ci8Z3OvnfJihHljloBBH4WG1RyXatFtSQOy0207m8MjRWAC2CO4U7b"
                + "T2AmJRDfUnKAwWzebCHLFN9Twheg900dAAPgBwBuFqjTa5RfBRcgTcT1eO+S8Ed6ApsnOMljAhdKAAAAAElFTkSuQmCC"

var iconDLNAGreen = "data:image/png;base64,iVBORw0KGgoAAAANSUhEUgAAABgAAAAYCAYAAADgdz34AAAABHNCSVQICAgIfAhkiAAAAnNJREF"
                + "USIm1Vc9rE0EU/nY3TaPU1B9YoWSNLVI1UEO8VjGQCKHWRD1IqfTgreAlFjHUg+hfYBAVxYPIgrciaSKixCpqW8lFS7V6aG0TEj"
                + "Fg0MRUi2Z3PJSs+2M2uxH9bvNm3vvem+/NG0YihOA/wmZ2IJFNAwCGZ+O6PcEbRcQdbOjP0CqoERH3c08MAyvhcbox1nUMh1wHs"
                + "J5rNSdolHEdvvadGN0xAAC4W5zGg08ZakWEEDVBIps2zfiEy4+bvlFwDCvb4gvjuDB/WyYJuwNgwKgrsBI81jOIcz2DaGHV0hEQ"
                + "7JscwWK1oKuEqsHfQJtgnYQRiUQmso9Nsz/JBxDa3GvYNcHnZ5H58l5lq4RT4Hyn9l80Cw4Ac5Ul3Cu+hMfRgd0bu3XZX11O6Xw"
                + "8jg76O4h09iG+9zS22J0QiYRUblKucHg2DkFxNi+uYOzNLcPEmLbEYZUGezZsx4uDV3RCWmkCGlit4Xz3cV1wAIi4gxC80aYJTE"
                + "eFEv28HxWNyN9q3+Fg7RCJBI5lUfjxGa51W1H6WcG21k16guv5R9ROmS69RWgqBhvDwcG1oFpbtZQUqy17pjSPRDYtjwxg7f5DU"
                + "zEAa3OqWluFRCSIRDQlYCRCiHNigLopeKNUYSthdUs28teJrISV4HVbb3sXNYbNyKlZ7GrjMVdeUtki7uAfkY3KVOKG7wyG+AB1"
                + "b6GaV62/HkkCULyDcjhp2ucjry7j0rs7Ovt44Rlelz/Ia8EbBctoxnUdVl7s0c4+DPFBODg7HhYzuLaYkAMr/wIqAQCUf63g6ce"
                + "ZpkaD0f/c8D+QCEEyZzzKBW8U/byfOlosEfwL/AZ9yBk6MV8BXwAAAABJRU5ErkJggg=="

var iconFileRed  = "data:image/png;base64,iVBORw0KGgoAAAANSUhEUgAAABgAAAAYCAYAAADgdz34AAAABHNCSVQICAgIfAhkiAAAAJxJR"
                + "EFUSIljYBgF5IL/DAz/ceEDMhr/3xpb/yfGHEZ8FhyU0cAq5/DkBuMBGY3/uuLCDMJnj+I0g4GBgYGJGFfgApdfvmUg5BOK"
                + "LCDGEootIGQJVSyAWYINsJBjmMP++RwOjomM////Z2RkZPzPwMDAcEBGA6sPyEpF2ID9kxsMjFjMo1oQ4QKjFoxaMGoBHSz"
                + "AW1SQYRjeymdoAgDd9jyx3CsGWQAAAABJRU5ErkJggg=="

var iconFileGreen = "data:image/png;base64,iVBORw0KGgoAAAANSUhEUgAAABgAAAAYCAYAAADgdz34AAAABHNCSVQICAgIfAhkiAAAAKdJR"
                + "EFUSIljYBgFBAAjLgm9Q3X/ccn9ePCagVdfkOGsfhtO/TDAhE/yx4PXWPGtuOmMny++ZzC+WIXTEURZQAgQYwlFFhBjCcUW"
                + "ELKEKhbALMEGWMgxzGH/fI4DjomM////Z2RkZPzPwMDAoLYoE6sP8CbTHw9eE20ph4IowyW7JgzzqBZEuMCoBaMWEAVoWxY"
                + "x4MlL1LIAL6C5BXjLIg4FUVrbPwQAAP4cQnQllyzuAAAAAElFTkSuQmCC"

var iconFileBlue = "data:image/png;base64,iVBORw0KGgoAAAANSUhEUgAAABgAAAAYCAYAAADgdz34AAAABHNCSVQICAgIfAhkiAAAAKZJRE"
                + "FUSIljYBgFBAAjLgnTlif/cck9vX2BwcPRjGFeghhO/TDAgk/y6e0LWMWfLfRh3MGw5X/Sglf/CVnCRMgF+MCO/acYkha8wu"
                + "lTii0gxhKKLSBkCVUsgFmCDeCNZFzAYf98jgOOPoz///9nZGRk/M/AwMAgFb8Fqw/wJlNcqQgbkFY1YDhdI4NhHtWCCBcYtW"
                + "DUglEL6GAB3rJIWtWA1vYPAQAAsLk0T5/6UqIAAAAASUVORK5CYII="

var iconFileYellow = "data:image/png;base64,iVBORw0KGgoAAAANSUhEUgAAABgAAAAYCAYAAADgdz34AAAABHNCSVQICAgIfAhkiAAAAKRJRE"
                + "FUSIljYBgFBAAjLon/Nxj+45J7dpaLQdg+iIFDZglO/TDAgk/y2VkurOLS0d8Yny5d9//Hk5j/hCxhIuQCfODtwXUMP57E4P"
                + "QpxRYQYwnFFhCyhCoWwCzBBvBGMi7gsH8+h7RjIuP///8ZGRkZ/zMwMDA8XcqF1Qd4kymuVIQNSBl/Y2DUwDSPakGEC4xaMG"
                + "rBqAV0sICsGg2nYViKiqEPAOK0NZUptwOwAAAAAElFTkSuQmCC"


var lastNodeID = 0;
var lastNode = null;

function sdJoinPath(dir, name) {
    if (!dir || dir === '/') return '/' + name;
    return dir.replace(/\/+$/, '') + '/' + name;
}

function sdParentPath(path) {
    if (!path || path === '/') return '/';
    var idx = path.lastIndexOf('/');
    return (idx <= 0) ? '/' : path.substring(0, idx);
}

function sdValidateName(name) {
    if (!name) return false;
    var t = name.trim();
    if (!t || t === '.' || t === '..') return false;
    return !(/[\\/:*?"<>|]/).test(t);
}

function sdUpdateSelectedPathUI(path) {
    var el = document.getElementById('sdSelectedPath');
    if (el) el.textContent = path || '/';
}

function deleteChildren(nodeId) {
    var ref = $('#audioFileTree').jstree(true);
    if (!ref) return;
    ref.open_node(nodeId);
    var node = ref.get_node(nodeId);
    if (node && node.children && node.children.length) {
        ref.delete_node(node.children.slice());
    }
}

function addFileDirectory(nodeId, content) {
    content.sort(fileNameSort);
    var ref = $('#audioFileTree').jstree(true);
    if (!ref) return;
    for (var i = 0; i < content.length; i++) {
        ref.create_node(nodeId, createChild(nodeId, content[i]));
    }
}

function refreshNode(ref, nodeId) {
    if (!ref || !nodeId) return;
    var node = ref.get_node(nodeId);
    if (!node || !node.data) return;
    getData("SD_GetFolder?" + encodeURIComponent(node.data.path), function(content) {
        deleteChildren(nodeId);
        addFileDirectory(nodeId, content);
        ref.open_node(nodeId);
    });
}

function getType(data) {
    if (data.dir) return "folder";
    if ((/\.(mp3|ogg|oga|wav|aac|m4a|flac|opus|m3u8)$/i).test(data.name)) return "audio";
    if ((/\.(png|jpg|jpeg|bmp|gif)$/i).test(data.name)) return "image";
    if ((/\.(m3u)$/i).test(data.name)) return "playlist";
    return "file";
}

function getData(path, callback) {
    var theUrl = path + '&version=' + Math.random().toString();
    var xhr = new XMLHttpRequest();
    xhr.timeout = 10000;
    xhr.open('GET', theUrl, true);
    xhr.onreadystatechange = function () {
        if (xhr.readyState === 4) {
            if (xhr.status !== 200) {
                console.log("getData error:", path, "status:", xhr.status);
            } else if (callback) {
                try {
                    callback(JSON.parse(xhr.responseText));
                } catch (e) {
                    console.error("JSON parse error on", path, e);
                }
            }
        }
    };
    xhr.send();
}

function sdCreateFolder(parentPath, folderName, parentNodeId) {
    var clean = (folderName || '').trim();
    if (!sdValidateName(clean)) {
        toastr.error('Invalid folder name. Avoid \\ / : * ? " < > |');
        return;
    }
    var fullPath = sdJoinPath(parentPath, clean);
    var ref = $('#audioFileTree').jstree(true);
    var xhr = new XMLHttpRequest();
    xhr.timeout = 8000;
    xhr.open('GET', 'SD_newFolder?' + encodeURIComponent(fullPath) + '&version=' + Math.random(), true);
    xhr.onreadystatechange = function () {
        if (xhr.readyState === 4) {
            if (xhr.status === 200) {
                toastr.success('Folder created: ' + fullPath);
            } else {
                toastr.error('Could not create folder (exists or busy): ' + fullPath);
            }
            if (ref && parentNodeId) refreshNode(ref, parentNodeId);
        }
    };
    xhr.send();
}

function sdRenameItem(srcPath, newName, parentNodeId) {
    var clean = (newName || '').trim();
    if (!srcPath || srcPath === '/') {
        toastr.warning('Root folder "/" cannot be renamed.');
        return;
    }
    if (!sdValidateName(clean)) {
        toastr.error('Invalid name. Avoid \\ / : * ? " < > |');
        return;
    }
    var dstPath = sdJoinPath(sdParentPath(srcPath), clean);
    if (dstPath === srcPath) return;
    var ref = $('#audioFileTree').jstree(true);
    var xhr = new XMLHttpRequest();
    xhr.timeout = 8000;
    var url = 'SD_rename?' + encodeURIComponent(srcPath) +
              '&' + encodeURIComponent(dstPath) + '&version=' + Math.random();
    xhr.open('GET', url, true);
    xhr.onreadystatechange = function () {
        if (xhr.readyState === 4) {
            if (xhr.status === 200) {
                toastr.success('Renamed to: ' + dstPath);
            } else {
                toastr.error('Rename failed (target exists or SD busy).');
            }
            if (ref && parentNodeId) refreshNode(ref, parentNodeId);
        }
    };
    xhr.send();
}

function sdDeleteItem(nodeId) {
    var ref = $('#audioFileTree').jstree(true);
    if (!ref || !nodeId) return;
    var node = ref.get_node(nodeId);
    if (!node || !node.data || node.data.path === '/') {
        toastr.warning('Root folder "/" cannot be deleted.');
        return;
    }
    var targetPath = node.data.path;
    var isDir = !!node.data.directory;
    var parentId = ref.get_parent(nodeId);
    var msg = isDir
        ? ('Delete folder "' + targetPath + '" and ALL files/subfolders inside it?')
        : ('Delete file "' + targetPath + '"?');
    if (!confirm(msg)) return;

    var xhr = new XMLHttpRequest();
    xhr.timeout = 15000;
    xhr.open('DELETE', 'SD/?' + encodeURIComponent(targetPath) + '&version=' + Math.random(), true);
    xhr.ontimeout = function () {
        toastr.error('Delete timed out: ' + targetPath);
    };
    xhr.onreadystatechange = function () {
        if (xhr.readyState === 4) {
            if (xhr.status === 200) {
                toastr.success('Deleted: ' + targetPath);
                if (parentId && parentId !== '#') {
                    lastNode = ref.get_node(parentId);
                    lastNodeID = parentId;
                    sdUpdateSelectedPathUI(lastNode.data.path);
                    refreshNode(ref, parentId);
                }
            } else {
                toastr.error('Could not delete (SD busy or protected): ' + targetPath);
            }
        }
    };
    xhr.send();
}

function sdGetRootNode(ref) {
    var roots = ref.get_node("#").children;
    return (roots && roots.length)
        ? ref.get_node(roots[0]) : null;
}

function sdGetSelectedNode(ref) {
    if (!ref) return null;
    var sel = ref.get_selected(true);
    if (sel && sel.length) {
        lastNode = sel[0];
        lastNodeID = sel[0].id;
        return sel[0];
    }
    if (lastNode && ref.get_node(lastNode.id)) {
        return ref.get_node(lastNode.id);
    }
    return sdGetRootNode(ref);
}

function sdCreateFolderBtn() {
    var ref = $("#audioFileTree").jstree(true);
    if (!ref) return;
    var t = sdGetSelectedNode(ref);
    if (!t || !t.data) return;
    var par = t.data.directory
        ? t : ref.get_node(ref.get_parent(t.id));
    if (!par || !par.data) par = sdGetRootNode(ref);
    var msg = "Create folder inside " + par.data.path + ":";
    var name = prompt(msg, "NewFolder");
    if (name !== null) {
        sdCreateFolder(par.data.path, name, par.id);
    }
}

function sdRenameBtn() {
    var ref = $("#audioFileTree").jstree(true);
    var t = sdGetSelectedNode(ref);
    if (!t || !t.data || t.data.path === "/") {
        toastr.warning("Select a folder or file first.");
        return;
    }
    var nm = prompt("Rename " + t.text + " to:", t.text);
    if (nm !== null) {
        sdRenameItem(t.data.path, nm, ref.get_parent(t.id));
    }
}

function sdDeleteBtn() {
    var ref = $("#audioFileTree").jstree(true);
    var t = sdGetSelectedNode(ref);
    if (!t || !t.data || t.data.path === "/") {
        toastr.warning("Select a folder or file to delete.");
        return;
    }
    sdDeleteItem(t.id);
}

function sdRefreshBtn() {
    var ref = $("#audioFileTree").jstree(true);
    var t = sdGetSelectedNode(ref);
    if (!t || !t.data) return;
    var dir = t.data.directory
        ? t : ref.get_node(ref.get_parent(t.id));
    if (dir) refreshNode(ref, dir.id);
}

function fileNameSort(a, b) {
    if (a.dir && !b.dir) return -1;
    if (!a.dir && b.dir) return 1;
    return a.name.localeCompare(b.name);
}

function createChild(nodeId, data) {
    var ref = $('#audioFileTree').jstree(true);
    var node = ref.get_node(nodeId);
    return {
        text: data.name,
        type: getType(data),
        data: {
            path: sdJoinPath(node.data.path, data.name),
            directory: data.dir
        },
        a_attr: { title: data.dir ? 'Folder' : (data.size + ' bytes') }
    };
}

function XmlHttpReq1(method, url, postmessage) {
    var ref = $('#audioFileTree').jstree(true);
    var theUrl = url + '&version=' + Math.random();
    var xhr = new XMLHttpRequest();
    xhr.timeout = 8000;
    xhr.open(method, theUrl, true);
    xhr.onreadystatechange = function () {
        if (xhr.readyState === 4) {
            var resp = xhr.responseText || '';
            if (resp.startsWith('SD_playFile=')) {
                resultstr3.value = "Audiofile is " + resp.substring(12);
            }
            if (resp === "refresh" && ref && lastNodeID) refreshNode(ref, lastNodeID);
        }
    };
    xhr.send(postmessage);
}

function uploadFile(files) {
    if (!files || !files.length) return;
    var ref = $('#audioFileTree').jstree(true);
    var target = lastNode || (ref ? sdGetRootNode(ref) : null);
    if (!target) return;
    var dirNode = target.data.directory ? target : ref.get_node(ref.get_parent(target.id));
    if (!dirNode) dirNode = sdGetRootNode(ref);

    var file = files[0];
    var fullTarget = sdJoinPath(dirNode.data.path, file.name);
    var theUrl = 'upload_player2sd?' + encodeURIComponent(fullTarget) + '&version=' + Math.random();
    var fd = new FormData(document.forms.form2);
    var xhr = new XMLHttpRequest();
    var startTime = new Date().getTime();
    xhr.open('POST', theUrl, true);
    xhr.upload.onprogress = function (e) {
        if (e.lengthComputable) {
            var pct = (e.loaded / e.total) * 100;
            var dt = Math.max((new Date().getTime() - startTime) / 1000, 0.05);
            var kbps = (e.loaded / dt) / 1024;
            $("#explorerUploadProgress").css('width', pct + "%").text(kbps.toFixed(1) + " KB/s");
        }
    };
    xhr.onreadystatechange = function () {
        if (xhr.readyState === 4) {
            $("#explorerUploadProgress").css('width', '0%').text("");
            document.getElementById('audioPlayer_File').value = null;
            refreshNode(ref, dirNode.id);
            if (xhr.status === 200) toastr.success('Uploaded: ' + fullTarget);
            else toastr.error('Upload failed: ' + fullTarget);
        }
    };
    xhr.send(fd);
}

$('#audioFileTree').on('select_node.jstree', function (e, data) {
    var ref = $('#audioFileTree').jstree(true);
    var node = data.node;
    lastNode = node;
    lastNodeID = node.id;
    resultstr3.value = node.data.path;
    sdUpdateSelectedPathUI(node.data.path);
    if (node.data.directory) {
        refreshNode(ref, node.id);
    }
});

function audioPlayer_buildFileSystemTree(path) {
    $('#audioFileTree').jstree({
        "core": {
            "check_callback": true,
            'force_text': true,
            'strings': { "Loading ...": "Please wait..." },
            "themes": { "stripes": true },
            'data': {
                text: '/',
                state: { opened: true },
                type: 'folder',
                children: [],
                data: { path: '/', directory: true }
            }
        },
        'types': {
            'folder':   { 'icon': iconFolderYellow },
            'file':     { 'icon': iconFileRed },
            'audio':    { 'icon': iconFileGreen },
            'image':    { 'icon': iconFileBlue },
            'playlist': { 'icon': iconFileYellow },
            'default':  { 'icon': iconFileRed }
        },
        plugins: ["contextmenu", "themes", "types"],
        contextmenu: {
            items: function (nodeId) {
                var ref = $('#audioFileTree').jstree(true);
                var node = ref.get_node(nodeId);
                var isRoot = (node.data.path === '/');
                var items = {};

                if (node.data.directory) {
                    items.play = {
                        label: "Play All",
                        action: function () {
                            XmlHttpReq1("GET", "SD_playAllFiles?" + encodeURIComponent(node.data.path), "playAll");
                        }
                    };
                    items.createDir = {
                        label: "New Folder",
                        action: function () {
                            var name = prompt('Create new folder inside "' + node.data.path + '":', 'NewFolder');
                            if (name !== null) sdCreateFolder(node.data.path, name, node.id);
                        }
                    };
                    items.refresh = {
                        label: "Refresh",
                        action: function () { refreshNode(ref, node.id); }
                    };
                }
                if ((/\.(mp3|ogg|oga|wav|aac|m4a|flac|opus|m3u)$/i).test(node.data.path)) {
                    items.play = {
                        label: "Play",
                        action: function () {
                            XmlHttpReq1("GET", "SD_playFile?" + encodeURIComponent(node.data.path), "play");
                        }
                    };
                }
                if (!isRoot) {
                    items.rename = {
                        label: "Rename",
                        action: function () {
                            var newName = prompt('Rename "' + node.text + '" to:', node.text);
                            if (newName !== null) sdRenameItem(node.data.path, newName, ref.get_parent(node.id));
                        }
                    };
                    items.delete = {
                        label: "Delete",
                        action: function () { sdDeleteItem(node.id); }
                    };
                }
                if (!node.data.directory) {
                    items.download = {
                        label: "Download",
                        action: function () {
                            var anchor = document.createElement('a');
                            anchor.href = "SD_Download?" + encodeURIComponent(node.data.path);
                            anchor.target = '_blank';
                            anchor.download = node.text;
                            document.body.appendChild(anchor);
                            anchor.click();
                            document.body.removeChild(anchor);
                        }
                    };
                }
                return items;
            }
        }
    });
    if (!path || path.length === 0) return;
    var ref = $('#audioFileTree').jstree(true);
    getData("SD_GetFolder?/", function(data) {
        ref.settings.core.data.children = [];
        data.sort(fileNameSort);
        for (var i = 0; i < data.length; i++) {
            ref.settings.core.data.children.push({
                text: data[i].name,
                type: getType(data[i]),
                data: { path: "/" + data[i].name, directory: data[i].dir },
                a_attr: { title: data[i].dir ? 'Folder' : (data[i].size + ' bytes') },
                children: []
            });
        }
        ref.refresh();
    });
}

function dlnaPlayer_buildFileSystemTree() {}

)=====" ;
#endif /* INDEX_JS_H_ */